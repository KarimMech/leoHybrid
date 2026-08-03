#include "AgentSat.h"
#include <algorithm>

Define_Module(AgentSat);

AgentSat::~AgentSat()
{
    cancelAndDelete(beaconEvt);
}

void AgentSat::initialize()
{
    beaconSentSig       = registerSignal("beaconSent");
    metricsSentSig      = registerSignal("metricsSent");
    headChangedSig      = registerSignal("headChanged");
    localDelaySig       = registerSignal("localDelay");
    localLossSig        = registerSignal("localLoss");
    becameControllerSig = registerSignal("becameController");

    isController       = par("isController");
    useAgentClustering = par("useAgentClustering");
    planeIndex         = par("planeIndex");
    satIndexInPlane    = par("satIndexInPlane");

    // Give each plane a slightly different baseline so the charts are not flat.
    // Outer planes are modelled as having longer control-plane paths.
    baseDelay = 0.015 + 0.008 * planeIndex;
    baseLoss  = 0.002 + 0.002 * planeIndex;

    beaconEvt = new cMessage("beaconEvt");
    scheduleAt(simTime() + par("beaconPeriod").doubleValue() * uniform(0.5, 1.0), beaconEvt);

    WATCH(clusterHeadId);
    WATCH(isController);
}

double AgentSat::currentDelay()
{
    // baseline + jitter, occasionally a congestion spike so GEO has something to react to
    double d = baseDelay + normal(0, 0.004);
    if (uniform(0, 1) < 0.05)
        d += exponential(0.05);
    return std::max(0.001, d);
}

double AgentSat::currentLoss()
{
    double l = baseLoss + normal(0, 0.002);
    return std::max(0.0, std::min(1.0, l));
}

void AgentSat::handleMessage(cMessage *msg)
{
    if (msg == beaconEvt) {
        if (useAgentClustering)
            sendBeacon();
        sendMetrics();                       // metrics always flow, clustering or not
        scheduleAt(simTime() + par("beaconPeriod").doubleValue(), beaconEvt);
        return;
    }

    if (auto hello = dynamic_cast<leohybrid::HelloMsg *>(msg)) {
        handleHello(hello);
        delete msg;
        return;
    }
    if (auto adv = dynamic_cast<leohybrid::ClusterAdv *>(msg)) {
        if (adv->getHeadId() != clusterHeadId) {
            clusterHeadId = adv->getHeadId();
            emit(headChangedSig, (long)1);
        }
        delete msg;
        return;
    }
    if (auto bc = dynamic_cast<leohybrid::BecomeController *>(msg)) {
        becomeController(bc->getControllerId());
        delete msg;
        return;
    }
    if (auto mc = dynamic_cast<leohybrid::MigrateController *>(msg)) {
        if (mc->getOldControllerId() == getId() && isController) {
            isController = false;
            EV_INFO << "Sat " << getId() << " demoted by GEO\n";
        }
        if (mc->getNewControllerId() == getId())
            becomeController(getId());
        delete msg;
        return;
    }

    delete msg;
}

void AgentSat::sendBeacon()
{
    auto hello = new leohybrid::HelloMsg("HELLO");
    hello->setSenderId(getId());
    hello->setByteLength(32);
    send(hello, "ctrlOut");
    emit(beaconSentSig, (long)1);

    electClusterHead();
}

void AgentSat::sendMetrics()
{
    double d = currentDelay();
    double l = currentLoss();

    auto m = new leohybrid::MetricsMsg("METRICS");
    m->setSenderId(getId());
    m->setAvgDelay(d);
    m->setPktLoss(l);
    m->setQueueLen(uniform(0, 5));
    m->setByteLength(64);
    send(m, "ctrlOut");

    emit(localDelaySig, d);
    emit(localLossSig, l);
    emit(metricsSentSig, (long)1);
}

void AgentSat::handleHello(HelloMsg *msg)
{
    NeighborInfo info;
    info.rtt = currentDelay();
    info.lastHeard = simTime();
    neighbors[msg->getSenderId()] = info;
}

void AgentSat::electClusterHead()
{
    int best = getId();
    for (auto &kv : neighbors)
        if (kv.first < best)
            best = kv.first;

    if (best != clusterHeadId) {
        clusterHeadId = best;
        emit(headChangedSig, (long)1);
        auto adv = new leohybrid::ClusterAdv("ADV");
        adv->setHeadId(clusterHeadId);
        adv->setByteLength(32);
        send(adv, "ctrlOut");
    }
}

void AgentSat::becomeController(int id)
{
    if (id == getId() && !isController) {
        isController = true;
        emit(becameControllerSig, (long)1);
        EV_INFO << "Sat " << getId() << " promoted to controller\n";
    }
}

void AgentSat::refreshDisplay() const
{
    // controllers turn gold in Qtenv so the topology is readable at a glance
    if (isController)
        getDisplayString().setTagArg("i", 1, "gold");
    else
        getDisplayString().setTagArg("i", 1, "");
}

void AgentSat::finish()
{
    recordScalar("planeIndex", planeIndex);
    recordScalar("isControllerAtEnd", isController ? 1 : 0);
    recordScalar("neighborsKnown", (long)neighbors.size());
}
