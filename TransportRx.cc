#ifndef TRANSPORTRX
#define TRANSPORTRX

#include <string.h>
#include <omnetpp.h>

#include "paquet_defs.h"

using namespace omnetpp;

class TransportRx : public cSimpleModule {
private:
    cMessage *sendFeedbackEvent;  // Para la cola feedback
    cMessage * endServiceEvent; 
    cQueue feedbackQueue;
    int bufferSize;
    cQueue rxBuffer;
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
    endServiceEvent = NULL;
}

TransportRx::~TransportRx() {
    cancelAndDelete(sendFeedbackEvent); // Elimina los punteros
    cancelAndDelete(endServiceEvent);
}

void TransportRx::initialize() {
  sendFeedbackEvent = new cMessage("sendfeedbackEvent");  // Creamos los eventos
  endServiceEvent = new cMessage("endService");
  
  feedbackQueue.setName("feedbackQueue"); // Inicializamos los parámetros
  bufferSize = par("bufferSize");
  rxBuffer.setName("RxBuffer");
}

void TransportRx::finish() {
}

void TransportRx::handleMessage(cMessage *msg) {
  if (msg == sendFeedbackEvent){  // Si es para la feedbackqueue
    if (!feedbackQueue.isEmpty()) {
        cPacket *ack = check_and_cast<cPacket *>(feedbackQueue.pop());
    
        cChannel *channel = gate("toOut$o")->findTransmissionChannel();     
        simtime_t serviceTime = (channel != nullptr) ? channel->calculateDuration(ack) : SIMTIME_ZERO;  // Si se cumple el () entonces se ejecuta el channel->, sino se ejecuta el SIMTIME_ZERO
        // send packet
        send(ack, "toOut$o");
        // start new service
        scheduleAt(simTime() + serviceTime, sendFeedbackEvent);   // Cuando empezar de nuevo
    }
    return;
  }

  else if (msg == endServiceEvent){   // Si es para cuando termine el evento
    if (!rxBuffer.isEmpty()) {
        cPacket *pkt1 = check_and_cast<cPacket *>(rxBuffer.pop());
    
        cChannel *channel = gate("toApp")->findTransmissionChannel();     
        simtime_t serviceTime = (channel != nullptr) ? channel->calculateDuration(pkt1) : SIMTIME_ZERO;
        // send packet
        send(pkt1, "toApp");
        // start new service
        scheduleAt(simTime() + serviceTime, endServiceEvent);   // Cuando empezar de nuevo
    }
    return;
  }

  // Si no es para la feedback ni para terminar se ejecuta loo siguiente

  cPacket *pkt = check_and_cast<cPacket *>(msg);  // Creo el paquete
  bool congestionMarked = pkt->hasPar("ecn") && pkt->par("ecn").boolValue();  // ecn es señal explícita de congesstión

  if (rxBuffer.getLength() >= bufferSize){  // Si superamos la capacidad del buffer
    delete pkt;
    return;
  }

  if (!endServiceEvent->isScheduled()) {    // Si no está programado para un momento
    scheduleAt(simTime(), endServiceEvent);
  }
  rxBuffer.insert(pkt);

  int freeBufferSlots =  bufferSize - rxBuffer.getLength(); // Cuanto espacio vacio tengo en el buffer
  
  cPacket *ack = new cPacket("ack");  // Creo un ACK
  ack->setByteLength(20);
  ack->setKind(ACK);  // Le asigno el tipo, ppongo 0 por arhoa ya que no tengo el enum del punto 1.
  ack->addPar("rwnd") = freeBufferSlots;  // Asigno los valores a rwnd y ecn
  ack->addPar("ecn") = congestionMarked;

  feedbackQueue.insert(ack);  // Inserta el ack en una cola interna antes de enviarlo a la feeabkcQueue
  if (!sendFeedbackEvent->isScheduled()) {
    simtime_t when = simTime();
    cChannel *channel = gate("toOut$o")->findTransmissionChannel();
    if (channel && channel->isBusy()) {
      when = channel->getTransmissionFinishTime();
    }
    scheduleAt(when, sendFeedbackEvent);
  }



  // Cuando EndServiceEvent -> rxBuffer.pop() -> send(toAPp) -> Calcular ServiceTIme con toApp
  
}

#endif /* TRANSPORTRX */
