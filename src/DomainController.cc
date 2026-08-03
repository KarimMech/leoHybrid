#include "DomainController.h"
#include <algorithm>
#include <cstring>
#include <cstdio>

Define_Module(DomainController);

static double dist2(const DomainController::Pt &a, const DomainController::Pt &b)
{
    double dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

DomainController::~DomainController()
{
    cancelAndDelete(kmeansEvt);
    cancelAndDelete(reportEvt);
}

void DomainController::initialize()
{
    reportsReceivedSig   = registerSignal("reportsReceived");
    domainAvgDelaySig    = registerSignal("domainAvgDelay");
    domainAvgLossSig     = registerSignal("domainAvgLoss");
    domainQueueLenSig    = registerSignal("domainQueueLen");
    activeSatsSig        = registerSignal("activeSats");
    kmeansRunsSig        = registerSignal("kmeansRuns");
    ctrlAssignmentsSig   = registerSignal("ctrlAssignments");
    migrationsAppliedSig = registerSignal("migrationsApplied");

    tileId    = par("tileId");
    kClusters = par("kClusters");
    useTiles  = par("useTiles");

    kmeansEvt = new cMessage("kmeansEvt");
    reportEvt = new cMessage("reportEvt");
    scheduleAt(simTime() + par("kMeansInterval"), kmeansEvt);
    scheduleAt(simTime() + par("reportInterval"), reportEvt);

    WATCH(tileId);
    WATCH(winCount);
}

void DomainController::handleMessage(cMessage *msg)
{
    // ---------- self messages ----------
    if (msg == reportEvt) {
        recordAndReport();
        scheduleAt(simTime() + par("reportInterval"), reportEvt);
        return;
    }
    if (msg == kmeansEvt) {
        if (useTiles)
            runKMeans(kClusters);
        scheduleAt(simTime() + par("kMeansInterval"), kmeansEvt);
        return;
    }

    // ---------- from GEO ----------
    if (auto mc = dynamic_cast<leohybrid::MigrateController *>(msg)) {
        emit(migrationsAppliedSig, (long)1);
        EV_INFO << "Tile " << tileId << ": applying migration "
                << mc->getOldControllerId() << " -> " << mc->getNewControllerId() << "\n";
        // relay the decision to the affected satellite if it lives in this tile
        auto copy = mc->dup();
        if (satGateIndex.count(mc->getNewControllerId()))
            sendToSat(mc->getNewControllerId(), copy);
        else
            delete copy;
        delete msg;
        return;
    }

    // ---------- from satellites ----------
    // Remember which gate reaches this satellite so we can answer it later.
    if (msg->getArrivalGate() != nullptr &&
        strcmp(msg->getArrivalGate()->getBaseName(), "fromSats") == 0)
    {
        int gi = msg->getArrivalGate()->getIndex();
        if (auto pkt = dynamic_cast<leohybrid::MetricsMsg *>(msg))
            satGateIndex[pkt->getSenderId()] = gi;
        else if (auto h = dynamic_cast<leohybrid::HelloMsg *>(msg))
            satGateIndex[h->getSenderId()] = gi;
    }

    if (auto m = dynamic_cast<leohybrid::MetricsMsg *>(msg)) {
        winDelaySum += m->getAvgDelay();
        winLossSum  += m->getPktLoss();
        winQueueSum += m->getQueueLen();
        winCount++;
        winSats.insert(m->getSenderId());
        emit(reportsReceivedSig, (long)1);
        delete msg;
        return;
    }

    if (auto adv = dynamic_cast<leohybrid::ClusterAdv *>(msg)) {
        // Placeholder coordinates. Replace with real orbital positions when you
        // wire in mobility; the k-means below is coordinate-agnostic.
        clusterHeads.push_back({uniform(0, 1), uniform(0, 1), adv->getHeadId()});
        if (clusterHeads.size() > 200)
            clusterHeads.erase(clusterHeads.begin());
        delete msg;
        return;
    }

    delete msg;
}

void DomainController::recordAndReport()
{
    if (winCount == 0) {
        emit(activeSatsSig, (long)0);
        return;
    }

    double avgDelay = winDelaySum / winCount;
    double avgLoss  = winLossSum / winCount;
    double avgQueue = winQueueSum / winCount;

    emit(domainAvgDelaySig, avgDelay);
    emit(domainAvgLossSig, avgLoss);
    emit(domainQueueLenSig, avgQueue);
    emit(activeSatsSig, (long)winSats.size());

    // forward the aggregate up to the GEO controller (scalar gate: no index)
    auto up = new leohybrid::MetricsMsg("DOMAIN_REPORT");
    up->setSenderId(tileId);
    up->setAvgDelay(avgDelay);
    up->setPktLoss(avgLoss);
    up->setQueueLen(avgQueue);
    up->setByteLength(64);
    send(up, "toGeo");

    winDelaySum = winLossSum = winQueueSum = 0;
    winCount = 0;
    winSats.clear();
}

void DomainController::runKMeans(int k)
{
    if ((int)clusterHeads.size() < k)
        return;

    emit(kmeansRunsSig, (long)1);

    std::vector<Pt> centroids(clusterHeads.begin(), clusterHeads.begin() + k);

    for (int iter = 0; iter < 10; ++iter) {
        std::vector<std::vector<Pt>> groups(k);
        for (auto &p : clusterHeads) {
            int best = 0;
            double bestd = dist2(p, centroids[0]);
            for (int i = 1; i < k; i++) {
                double d = dist2(p, centroids[i]);
                if (d < bestd) { bestd = d; best = i; }
            }
            groups[best].push_back(p);
        }
        for (int i = 0; i < k; i++) {
            if (groups[i].empty())
                continue;
            double sx = 0, sy = 0;
            for (auto &p : groups[i]) { sx += p.x; sy += p.y; }
            centroids[i].x = sx / groups[i].size();
            centroids[i].y = sy / groups[i].size();
            centroids[i].satId = groups[i][0].satId;
        }
    }
    assignControllers(centroids);
}

void DomainController::assignControllers(const std::vector<Pt> &centroids)
{
    for (auto &c : centroids) {
        auto msg = new leohybrid::BecomeController("BECOME_CTRL");
        msg->setControllerId(c.satId);
        msg->setByteLength(32);
        if (satGateIndex.count(c.satId)) {
            sendToSat(c.satId, msg);
            emit(ctrlAssignmentsSig, (long)1);
        }
        else {
            delete msg;   // that satellite is not attached to this tile
        }
    }
}

void DomainController::sendToSat(int satId, cMessage *msg)
{
    auto it = satGateIndex.find(satId);
    if (it == satGateIndex.end() || it->second >= gateSize("toSats")) {
        delete msg;
        return;
    }
    // toSats is a VECTOR gate: the index is mandatory
    send(msg, "toSats", it->second);
}

void DomainController::refreshDisplay() const
{
    char buf[64];
    sprintf(buf, "tile %d | %ld sats", tileId, (long)satGateIndex.size());
    getDisplayString().setTagArg("t", 0, buf);
}

void DomainController::finish()
{
    recordScalar("tileId", tileId);
    recordScalar("satsAttached", (long)satGateIndex.size());
}
