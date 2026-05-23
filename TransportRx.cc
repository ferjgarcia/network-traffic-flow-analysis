#ifndef TRANSPORTRX
#define TRANSPORTRX

#include <string.h>
#include <omnetpp.h>

using namespace omnetpp;

class TransportRx : public cSimpleModule {
private:
    cMessage *sendFeedbackEvent;
    cQueue feedbackQueue;
public:
    TransportRx();
    virtual ~TransportRx();
protected:
    virtual void initialize();
    virtual void finish();
    virtual void handleMessage(cMessage *msg);
};
Define_Module(TransportRx);

TransportRx::TransportRx() {
    sendFeedbackEvent = NULL;        // Se los inicializa en null porque son punteros
}

TransportRx::~TransportRx() {
    cancelAndDelete(sendFeedbackEvent);
}

cOutVector packetGenVector;

void TransportRx::initialize() {

    sendFeedbackEvent = new cMessage("sendEvent");

    bool congestionMarked = pkt->hasPar("ecn") && pkt->par("ecn").boolValue();  // ecn es señal explícita de congesstión
    int freeBufferSlots = bufferSize - buffer.getLength()

    cPacket *ack = new cPacket("ack");  // Creo un ACK
    ack->setByteLength(20);
    ack->setKind(ACK);  // Le asigno el tipo
    ack->addPar("rwnd") = freeBufferSlots;  // Está compuesto por rwnd
    ack->addPar("ecn") = congestionMarked;                  // y ecn.
    
    feedbackQueue.insert(ack);  // Inserta el ack en una cola interna antes de enviarlo a la feeabkc queue
}

void TransportRx::finish() {
}

void TransportRx::handleMessage(cMessage *msg) {
  ack = feedbackQueue.pop()
  send(ack, "toOut$o");   // Lo enviamos afuera al ACK para la feedbackqueue
  
    if (!sendFeedbackEvent->isScheduled()) {
      simtime_t when = simTime();
      cChannel *channel = gate("toOut$o")->findTransmissionChannel();
      if (channel && channel->isBusy()) {
        when = channel->getTransmissionFinishTime();
      }
      scheduleAt(when, sendFeedbackEvent);
    }
    
}

#endif /* TRANSPORTRX */
