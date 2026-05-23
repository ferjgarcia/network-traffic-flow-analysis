#ifndef TRANSPORTTX
#define TRANSPORTTX

#include <omnetpp.h>

using namespace omnetpp;

class TransportTx : public cSimpleModule {
private:
    cQueue txBuffer; //buffer para el generador
    int bufferSize;
    cMessage *sendDataEvent; 

    // windows
    double cwnd;// congestion windows
    int rwnd;   // receiver window
    int inFlight;// enviados, sin akc

    cOutVector cwndVector;
    cOutVector inFlightVector;
    cOutVector txBufferSizeVector;

protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
    virtual void finish() override;
};

Define_Module(TransportTx);
#endif
