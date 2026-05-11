#ifndef QUEUE
#define QUEUE

#include <string.h>
#include <omnetpp.h>

using namespace omnetpp;

class Queue: public cSimpleModule {
private:
    cQueue buffer;
    cMessage *endServiceEvent;
    int bufferSize;
    long droppedPackets;
    cOutVector bufferSizeVector;
    cOutVector packetDropVector;
    //simtime_t serviceTime;
public:
    Queue();
    virtual ~Queue();
protected:
    virtual void initialize();
    virtual void finish();
    virtual void handleMessage(cMessage *msg);
};

Define_Module(Queue);

Queue::Queue() {
    endServiceEvent = NULL;
}

Queue::~Queue() {
    cancelAndDelete(endServiceEvent);
}

void Queue::initialize() {
    buffer.setName("buffer");
    endServiceEvent = new cMessage("endService");

    bufferSize = par("bufferSize");
    droppedPackets = 0;

    bufferSizeVector.setName("bufferSize");
    packetDropVector.setName("packetDrop");
}

void Queue::finish() {
    recordScalar("Dropped packets", droppedPackets);
}

void Queue::handleMessage(cMessage *msg) {

    // if msg is signaling an endServiceEvent
    if (msg == endServiceEvent) {
        // if packet in buffer, send next one
        if (!buffer.isEmpty()) {
            // dequeue packet
            cMessage *msg2 = (cMessage *) buffer.pop();
            cPacket *pkt = check_and_cast<cPacket *>(msg2);
            
            cChannel *channel = gate("out")->findTransmissionChannel();
            simtime_t serviceTime = (channel != nullptr) ? channel->calculateDuration(pkt) : SIMTIME_ZERO;
            // send packet
            send(pkt, "out");
            bufferSizeVector.record(buffer.getLength());
            // start new service
            //serviceTime = par("serviceTime");
            scheduleAt(simTime() + serviceTime, endServiceEvent);
        }
        return;
    }
    // controlamos el limite del buffer antes de encolar
    if (buffer.getLength() >= bufferSize) {
        droppedPackets++;
        packetDropVector.record(droppedPackets);
        delete msg;
        return;
    }

    buffer.insert(msg);
    bufferSizeVector.record(buffer.getLength());

    if (!endServiceEvent->isScheduled()) {
        scheduleAt(simTime(), endServiceEvent);
    }
}

#endif /* QUEUE */
