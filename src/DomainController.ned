package leohybrid;

simple DomainController
{
    parameters:
        int tileId;
        double kMeansInterval @unit(s) = default(300s);
        double reportInterval @unit(s) = default(30s);   // how often we report up to GEO
        int kClusters = default(5);
        bool useTiles = default(true);

        // ---- signals ----
        @signal[reportsReceived](type=long);
        @signal[domainAvgDelay](type=double);
        @signal[domainAvgLoss](type=double);
        @signal[domainQueueLen](type=double);
        @signal[activeSats](type=long);
        @signal[kmeansRuns](type=long);
        @signal[ctrlAssignments](type=long);
        @signal[migrationsApplied](type=long);

        // ---- statistics ----
        @statistic[reportsReceived](title="metric reports received"; record=count);
        @statistic[domainAvgDelay](title="domain average delay"; unit=s;
            record=mean,max,vector; interpolationmode=linear);
        @statistic[domainAvgLoss](title="domain average packet loss";
            record=mean,max,vector; interpolationmode=linear);
        @statistic[domainQueueLen](title="domain average queue length";
            record=mean,max,vector; interpolationmode=linear);
        @statistic[activeSats](title="satellites reporting in window";
            record=mean,vector; interpolationmode=sample-hold);
        @statistic[kmeansRuns](title="k-means executions"; record=count);
        @statistic[ctrlAssignments](title="controller assignments issued";
            record=count,vector; interpolationmode=none);
        @statistic[migrationsApplied](title="migrations applied from GEO";
            record=count,vector; interpolationmode=none);

        @display("i=block/control");

    gates:
        input fromSats[];
        output toSats[];
        input fromGeo;
        output toGeo;
}
