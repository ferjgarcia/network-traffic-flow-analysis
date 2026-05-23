#ifndef TRANSPORT_TX
#define TRANSPORT_TX

#include <omnetpp.h>

using namespace omnetpp;

class TransportTx : public cSimpleModule {
protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
};

Define_Module(TransportTx);

void TransportTx::initialize() {
    // Vacío, es un stub
}

void TransportTx::handleMessage(cMessage *msg) {
    if (msg->getArrivalGate() == gate("toApp")) {
        // Lo enviamos directamente a la redd
        send(msg, "toOut$o");
    } 
    // Sino son los ACK
    else {
        // No me importan
        delete msg;
    }
}

#endif /* TRANSPORT_TX */