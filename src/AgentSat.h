#ifndef __LEOHYBRID_AGENTSAT_H_
#define __LEOHYBRID_AGENTSAT_H_

#include <omnetpp.h>
#include <map>
#include "ClusterMessages_m.h"

using namespace omnetpp;
using namespace leohybrid;

class AgentSat : public cSimpleModule
{
  protected:
    struct NeighborInfo {
        double rtt = 0;
        simtime_t lastHeard = SIMTIME_ZERO;
    };

    // ---- parameters / state ----
    bool isController = false;
    bool useAgentClustering = true;
    int  clusterHeadId = -1;
    int  planeIndex = 0;
    int  satIndexInPlane = 0;

    double baseDelay = 0.02;    // per-satellite baseline, set in initialize()
    double baseLoss  = 0.005;

    cMessage *beaconEvt = nullptr;

    // ---- signals ----
    simsignal_t beaconSentSig;
    simsignal_t metricsSentSig;
    simsignal_t headChangedSig;
    simsignal_t localDelaySig;
    simsignal_t localLossSig;
    simsignal_t becameControllerSig;

    std::map<int, NeighborInfo> neighbors;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;
    virtual void refreshDisplay() const override;

    void sendBeacon();
    void sendMetrics();
    void handleHello(HelloMsg *msg);
    void electClusterHead();
    void becomeController(int id);

    double currentDelay();
    double currentLoss();

  public:
    virtual ~AgentSat();
};

#endif
