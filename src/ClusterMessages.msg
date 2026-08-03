namespace leohybrid;

class HelloMsg extends omnetpp::cPacket
{
    int senderId;
}

class MetricsMsg extends omnetpp::cPacket
{
    int senderId;
    double avgDelay;
    double pktLoss;
    double queueLen;
}

class ClusterAdv extends omnetpp::cPacket
{
    int headId;
}

class BecomeController extends omnetpp::cPacket
{
    int controllerId;
}

class MigrateController extends omnetpp::cPacket
{
    int oldControllerId;
    int newControllerId;
}
