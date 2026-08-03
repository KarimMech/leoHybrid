#ifndef __LEOHYBRID_GEOCONTROLLER_H_
#define __LEOHYBRID_GEOCONTROLLER_H_

#include <omnetpp.h>
#include <map>
#include "ClusterMessages_m.h"

using namespace omnetpp;
using namespace leohybrid;

class GeoController : public cSimpleModule
{
  protected:
    simtime_t reassessInterval;
    simtime_t cooldownBase;
    double delayThreshold = 0.05;
    double lossThreshold  = 0.015;

    cMessage *reassessEvt = nullptr;
    simtime_t cooldownUntil = SIMTIME_ZERO;

    struct Stats {
        double delaySum = 0;
        double lossSum  = 0;
        int    count    = 0;
        int    gateIndex = -1;      // toDomain[] index that reaches this domain
    };
    // key = tileId reported by the domain controller
    std::map<int, Stats> domainStats;

    long totalMigrations = 0;

    // ---- signals ----
    simsignal_t domainReportsSig;
    simsignal_t globalAvgDelaySig;
    simsignal_t globalAvgLossSig;
    simsignal_t worstDomainDelaySig;
    simsignal_t domainsOverThresholdSig;
    simsignal_t migrationSig;
    simsignal_t migrationBlockedSig;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void refreshDisplay() const override;
    virtual void finish() override;

    bool inCooldown() const { return simTime() < cooldownUntil; }
    void startCooldown()    { cooldownUntil = simTime() + cooldownBase; }

    void handleMetrics(MetricsMsg *m);
    void reassessControllers();
    int  pickBestDomain() const;

  public:
    virtual ~GeoController();
};

#endif
