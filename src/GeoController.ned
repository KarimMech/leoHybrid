package leohybrid;

simple GeoController
{
    parameters:
        double reassessInterval @unit(s) = default(60s);
        double cooldownBase     @unit(s) = default(120s);
        double delayThreshold   @unit(s) = default(0.05s);  // 50 ms
        double lossThreshold             = default(0.015);  // 1.5 %

        // ---- signals ----
        @signal[domainReports](type=long);
        @signal[globalAvgDelay](type=double);
        @signal[globalAvgLoss](type=double);
        @signal[worstDomainDelay](type=double);
        @signal[domainsOverThreshold](type=long);
        @signal[migration](type=long);
        @signal[migrationBlocked](type=long);

        // ---- statistics ----
        @statistic[domainReports](title="aggregated reports from domains"; record=count);
        @statistic[globalAvgDelay](title="constellation-wide average delay"; unit=s;
            record=mean,max,vector; interpolationmode=linear);
        @statistic[globalAvgLoss](title="constellation-wide average loss";
            record=mean,max,vector; interpolationmode=linear);
        @statistic[worstDomainDelay](title="worst domain average delay"; unit=s;
            record=mean,max,vector; interpolationmode=linear);
        @statistic[domainsOverThreshold](title="domains exceeding SLA";
            record=mean,max,vector; interpolationmode=sample-hold);
        @statistic[migration](title="controller migrations triggered";
            record=count,vector; interpolationmode=none);
        @statistic[migrationBlocked](title="migrations suppressed by cooldown";
            record=count,vector; interpolationmode=none);

        @display("i=block/control");

    gates:
        input fromDomain[];
        output toDomain[];
}
