#include "GeoController.h"
#include <cstdio>
#include <limits>

Define_Module(GeoController);

GeoController::~GeoController()
{
    cancelAndDelete(reassessEvt);
}

void GeoController::initialize()
{
    domainReportsSig        = registerSignal("domainReports");
    globalAvgDelaySig       = registerSignal("globalAvgDelay");
    globalAvgLossSig        = registerSignal("globalAvgLoss");
    worstDomainDelaySig     = registerSignal("worstDomainDelay");
    domainsOverThresholdSig = registerSignal("domainsOverThreshold");
    migrationSig            = registerSignal("migration");
    migrationBlockedSig     = registerSignal("migrationBlocked");

    reassessInterval = par("reassessInterval");
    cooldownBase     = par("cooldownBase");
    delayThreshold   = par("delayThreshold").doubleValue();
    lossThreshold    = par("lossThreshold").doubleValue();

    reassessEvt = new cMessage("reassessEvt");
    scheduleAt(simTime() + reassessInterval, reassessEvt);

    WATCH(totalMigrations);
    WATCH(cooldownUntil);
}

void GeoController::handleMessage(cMessage *msg)
{
    if (msg == reassessEvt) {
        reassessControllers();
        scheduleAt(simTime() + reassessInterval, reassessEvt);
        return;
    }

    if (auto mm = dynamic_cast<MetricsMsg *>(msg)) {
        handleMetrics(mm);
        delete mm;
        return;
    }

    delete msg;
}

void GeoController::handleMetrics(MetricsMsg *m)
{
    auto &s = domainStats[m->getSenderId()];
    s.delaySum += m->getAvgDelay();
    s.lossSum  += m->getPktLoss();
    s.count++;
    // fromDomain[i] and toDomain[i] belong to the same domain controller,
    // so the arrival index is also the reply index.
    if (m->getArrivalGate() != nullptr)
        s.gateIndex = m->getArrivalGate()->getIndex();
    emit(domainReportsSig, (long)1);
}

void GeoController::reassessControllers()
{
    if (domainStats.empty())
        return;

    double globalDelay = 0, globalLoss = 0;
    double worstDelay = 0;
    int worstDomain = -1;
    long over = 0;
    int domains = 0;

    for (auto &kv : domainStats) {
        const Stats &s = kv.second;
        if (s.count == 0)
            continue;
        double avgDelay = s.delaySum / s.count;
        double avgLoss  = s.lossSum / s.count;
        globalDelay += avgDelay;
        globalLoss  += avgLoss;
        domains++;

        if (avgDelay > delayThreshold || avgLoss > lossThreshold)
            over++;
        if (avgDelay > worstDelay) {
            worstDelay = avgDelay;
            worstDomain = kv.first;
        }
    }

    if (domains > 0) {
        emit(globalAvgDelaySig, globalDelay / domains);
        emit(globalAvgLossSig, globalLoss / domains);
        emit(worstDomainDelaySig, worstDelay);
        emit(domainsOverThresholdSig, over);
    }

    bool needsAction = (worstDomain >= 0 && worstDelay > delayThreshold);

    if (needsAction && inCooldown()) {
        emit(migrationBlockedSig, (long)1);
        EV_INFO << "GEO: domain " << worstDomain << " over SLA but cooldown active until "
                << cooldownUntil << "\n";
    }
    else if (needsAction) {
        int target = pickBestDomain();
        const Stats &ws = domainStats[worstDomain];
        if (target >= 0 && target != worstDomain && ws.gateIndex >= 0) {
            auto m = new MigrateController("MIGRATE_CTRL");
            m->setOldControllerId(worstDomain);
            m->setNewControllerId(target);
            m->setByteLength(32);
            // toDomain is a VECTOR gate: the index is mandatory
            send(m, "toDomain", ws.gateIndex);

            totalMigrations++;
            emit(migrationSig, (long)1);
            startCooldown();
            EV_INFO << "GEO: migrating control of domain " << worstDomain
                    << " (avgDelay=" << worstDelay << "s) toward domain " << target << "\n";
        }
    }

    // start a fresh observation window
    for (auto &kv : domainStats) {
        kv.second.delaySum = 0;
        kv.second.lossSum  = 0;
        kv.second.count    = 0;
    }
}

int GeoController::pickBestDomain() const
{
    int best = -1;
    double bestDelay = std::numeric_limits<double>::max();
    for (auto &kv : domainStats) {
        const Stats &s = kv.second;
        if (s.count == 0)
            continue;
        double avgDelay = s.delaySum / s.count;
        if (avgDelay < bestDelay) {
            bestDelay = avgDelay;
            best = kv.first;
        }
    }
    return best;
}

void GeoController::refreshDisplay() const
{
    char buf[80];
    sprintf(buf, "GEO | domains=%d | migrations=%ld",
            (int)domainStats.size(), totalMigrations);
    getDisplayString().setTagArg("t", 0, buf);
}

void GeoController::finish()
{
    recordScalar("totalMigrations", totalMigrations);
    recordScalar("domainsKnown", (long)domainStats.size());
}
