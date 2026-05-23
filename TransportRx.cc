#ifndef TRANSPORTRX
#define TRANSPORTRX

#include <omnetpp.h>
#include <string.h>
#include <vector>
#include "paquet_defs.h"

using namespace omnetpp;

class TransportRx : public cSimpleModule {
private:
  cMessage *sendFeedbackEvent; // Para la cola feedback
  cMessage *endServiceEvent;
  cQueue feedbackQueue;
  int bufferSize;
  cQueue rxBuffer;

  int pcktCounter //para acks acumulativos
  std::vector<bool> congestionHistory; // historial de ecn (true/false)

public:
  TransportRx();
  virtual ~TransportRx();

protected:
  virtual void initialize();
  virtual void finish();
  virtual void handleMessage(cMessage *msg);
};
Define_Module(TransportRx);

TransportRx::TransportRx() { // constructor
  sendFeedbackEvent = NULL;  // Se los inicializa en null porque son punteros
  endServiceEvent = NULL;
}

TransportRx::~TransportRx() { // destructor
  cancelAndDelete(sendFeedbackEvent);
  cancelAndDelete(endServiceEvent);
}

void TransportRx::initialize() { // corre al arrancar la simulacion
  sendFeedbackEvent = new cMessage("sendfeedbackEvent");
  endServiceEvent = new cMessage("endService");

  feedbackQueue.setName("feedbackQueue");
  bufferSize = par("bufferSize");
  rxBuffer.setName("RxBuffer");

  int pcktCounter = 0; 
}

void TransportRx::finish() {}

void TransportRx::handleMessage(
    cMessage *msg) { // cada vez q pasa algo, omnet llama a esta f
  if (msg ==
      sendFeedbackEvent) { // Si es para la feedbackqueue: para mandar acks
    if (!feedbackQueue.isEmpty()) {
      cPacket *ack = check_and_cast<cPacket *>(
          feedbackQueue.pop()); // si el msj q llego es de feedback, y la cola
                                // interna tieneacks, pop

      // calcula el tiempo de transmision
      cChannel *channel = gate("toOut$o")->findTransmissionChannel();
      simtime_t serviceTime =
          (channel != nullptr)
              ? channel->calculateDuration(ack)
              : SIMTIME_ZERO; // Si se cumple el () entonces se ejecuta el
                              // channel->, sino se ejecuta el SIMTIME_ZERO
      // send packet: envia el ack a la red
      send(ack, "toOut$o");
      // start new service: se programa para cuando el canal se libere: durante
      // este tiempo el canal esta ocupado
      scheduleAt(simTime() + serviceTime,
                 sendFeedbackEvent); // Cuando empezar de nuevo
    }
    return;
  }

  else if (msg == endServiceEvent) { // Si es para cuando termine el evento:
                                     // para mandar pkt de datos
    if (!rxBuffer.isEmpty()) {
      cPacket *pkt1 =
          check_and_cast<cPacket *>(rxBuffer.pop()); // saca un pkt de datos

      // calcula el tiempo de transmision
      cChannel *channel = gate("toApp")->findTransmissionChannel();
      simtime_t serviceTime = (channel != nullptr)
                                  ? channel->calculateDuration(pkt1)
                                  : SIMTIME_ZERO;
      // send packet
      send(pkt1, "toApp");
      // start new service: se vuelve a programar para cuando el canal se libere
      scheduleAt(simTime() + serviceTime,
                 endServiceEvent); // Cuando empezar de nuevo
    }
    return;
  }


  // Si no es para la feedback ni para terminar se ejecuta loo siguiente
  // ie: la llegada de un paquete real desde la reded al nodo Rx
  cPacket *pkt = check_and_cast<cPacket *>(msg); // Creo el paquete

  // DETECCION DE CONGESTION
  bool congestionMarked =
      pkt->hasPar("ecn") &&
      pkt->par("ecn")
          .boolValue(); // ecn es señal explícita de congesstión// ie ecn TRUE
                        // SI LA COLA DE LA RED ESTA SATURADA

  // CONTROL DE FLUJO
  if (rxBuffer.getLength() >= bufferSize) {
    delete pkt; // si no hay espacio en el buffer de llegada, dropea el paquete
                // (overllow)
    return;
  }

  if (!endServiceEvent->isScheduled()) { // si el servidor estaba durmiendo
    scheduleAt(simTime(), endServiceEvent);
  }

  rxBuffer.insert(pkt); // inserta el pkt en el buffer si tiene espacio

  // ACK DE RESPUESTA
  pcktCounter++; //cuento el paquete q se acaba de insertar al buffer

  //ACKS ACUMULATIVOS//liberal el canal 
  if (pcktCounter >= 2 ) { //mas parecido a tcp real: encola un ack cuando el contador llega a 2
                          // baja el inflight de pkts, entonces sube el gooodput y baja el delay
    
    //ventana de congestion: hago q el transmisor reciba que hay congestion solo 
    // si viene sufriendo la red sostenidamente-> mas estable
    congestionHistory.push_back(congestionMarked); //agrega un elemento al final del vector(t/f)
    if (congestionHistory.size() > 10) {
        congestionHistory.erase(congestionHistory.begin()); //elimina el booleano mas viejo
    }
    int ecnCount = 0;
    for (bool status : congestionHistory) {
        if (status) ecnCount++; //cuenta cuantos pkt vienen congestionados
    }
    bool filteredCongestion = (ecnCount >= 4); // filtro: 40% EDITABLE!!! :)--------------------
    
    // int freeBufferSlots =
    //     bufferSize - rxBuffer.getLength(); // espacio vacio del buffer

    //ventana de recepcion - voy a anticipar si se esta llenando el receptor exponencialmente, 
    //miento para decir q la rwnd es mas chica de la real entonces empieza a frenar de a poco
    //antes q el buffer colapse totalmente
    int realFreeBufferSlots = bufferSize - rxBuffer.getLength();
    int rwndLie = realFreeBufferSlots;
    if (rxBuffer.getLength() > (bufferSize * 0.7)) { //filtro: 70% de la cap total del buffer
      rwndLie = realFreeBufferSlots * 0.5;  //le digo q solo me queda la mitad de la cap real
    }

    cPacket *ack = new cPacket("ack"); // Creo un ACK
    ack->setByteLength(20);
    ack->setKind(ACK);
    ack->addPar("rwnd") = rwndLie; // Asigno los valores a rwnd y ecn
    ack->addPar("ecn") = filteredCongestion;
  
    feedbackQueue.insert(ack); // Inserta el ack en una cola interna antes de
                               // enviarlo a la feeabkcQueue

    pcktCounter = 0;

    if (!sendFeedbackEvent->isScheduled()) {
      simtime_t when = simTime();
      cChannel *channel = gate("toOut$o")->findTransmissionChannel();
      if (channel && channel->isBusy()) {
        when = channel->getTransmissionFinishTime();
      }
      scheduleAt(when, sendFeedbackEvent); // agenda el envio para el milisg
                                           // exacto q se desocupe el canal
    }
  }

  // Cuando EndServiceEvent -> rxBuffer.pop() -> send(toAPp) -> Calcular
  // ServiceTIme con toApp
}

#endif /* TRANSPORTRX */
