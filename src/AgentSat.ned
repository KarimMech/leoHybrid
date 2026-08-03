package leohybrid;

simple AgentSat
{
    parameters:
        double beaconPeriod @unit(s) = default(5s);
        bool useAgentClustering = default(true);
        bool isController = default(false);
        int planeIndex;
        int satIndexInPlane;

        // ---- signals ----
        @signal[beaconSent](type=long);
        @signal[metricsSent](type=long);
        @signal[headChanged](type=long);
        @signal[localDelay](type=double);
        @signal[localLoss](type=double);
        @signal[becameController](type=long);

        // ---- statistics ----
        @statistic[beaconSent](title="beacons sent"; record=count);
        @statistic[metricsSent](title="metric reports sent"; record=count);
        @statistic[headChanged](title="cluster-head changes"; record=count,vector;
            interpolationmode=none);
        @statistic[localDelay](title="measured control-plane delay"; unit=s;
            record=mean,max,vector; interpolationmode=linear);
        @statistic[localLoss](title="measured packet loss"; record=mean,max,vector);
        @statistic[becameController](title="promoted to controller"; record=count);

        @display("i=misc/satellite");

    gates:
        input ctrlIn;
        output ctrlOut;
}
