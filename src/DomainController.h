#ifndef __LEO_DOMAINCONTROLLER_H_
#define __LEO_DOMAINCONTROLLER_H_

#include <omnetpp.h>
#include <vector>
#include <map>
#include <set>
#include "ClusterMessages_m.h"

using namespace omnetpp;
using namespace leohybrid;

class DomainController : public cSimpleModule
{
  public:
    struct Pt { double x; double y; int satId; };

  protected:
    // ---- events ----
    cMessage *kmeansEvt = nullptr;
    cMessage *reportEvt = nullptr;

    // ---- parameters ----
    int  tileId = -1;
    int  kClusters = 5;
    bool useTiles = true;

    // ---- clustering state ----
    std::vector<Pt> clusterHeads;

    // ---- metric window (reset every reportInterval) ----
    double winDelaySum = 0;
    double winLossSum  = 0;
    double winQueueSum = 0;
    long   winCount    = 0;
    std::set<int> winSats;

    // satId -> index of the toSats[] gate that reaches it
    std::map<int, int> satGateIndex;

    // ---- signals ----
    simsignal_t reportsReceivedSig;
    simsignal_t domainAvgDelaySig;
    simsignal_t domainAvgLossSig;
    simsignal_t domainQueueLenSig;
    simsignal_t activeSatsSig;
    simsignal_t kmeansRunsSig;
    simsignal_t ctrlAssignmentsSig;
    simsignal_t migrationsAppliedSig;

  protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void refreshDisplay() const override;
    virtual void finish() override;

    void recordAndReport();
    void runKMeans(int k);
    void assignControllers(const std::vector<Pt> &centroids);
    void sendToSat(int satId, cMessage *msg);

  public:
    virtual ~DomainController();
};

#endif
