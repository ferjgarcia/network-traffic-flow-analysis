#ifndef TRANSPORTTX
#define TRANSPORTTX

#include <omnetpp.h>

using namespace omnetpp;

class TransportTx : public cSimpleModule {
private:
  cQueue txBuffer; // buffer para el generador
  int bufferSize;
  cMessage *sendDataEvent;

  // windows
  double cwnd;  // congestion window
  int rwnd;     // receiver window
  int inFlight; // enviados, sin akc

  cOutVector cwndVector;
  cOutVector inFlightVector;
  cOutVector txBufferSizeVector;
  cOutVector effectiveWindowVector;

public:
  TransportTx();
  virtual ~TransportTx();

protected:
  virtual void initialize() override;
  virtual void handleMessage(cMessage *msg) override;
  virtual void finish() override;
};

Define_Module(TransportTx);

TransportTx::TransportTx() { // constructor
  sendDataEvent = NULL;
}

TransportTx::~TransportTx() { // destructor
  cancelAndDelete(sendDataEvent);
}

void TransportTx::finish() {}

void TransportTx::initialize() { // corre al arrancar la simulacion
  sendDataEvent = new cMessage("sendDataEvent");

  bufferSize = par("bufferSize");
  txBuffer.setName("TxBuffer");

  effectiveWindowVector.setName("effectiveWindow");

  cwnd = 2.0;   // (Slow Start) tipo tahoe o reno ----editable!!!!
  rwnd = 100;   // capacidad del buffer rx
  inFlight = 0; // no hay nada en la red

  cwndVector.setName("cwnd");
  inFlightVector.setName("inFlight");
  txBufferSizeVector.setName("txBufferSize");
}

void TransportTx::handleMessage(cMessage *msg) {
  if (msg->getArrivalGate() == gate("toApp")) {   // pkt nuevo desde generator
    cPacket *pkt = check_and_cast<cPacket *>(msg); //pkt de la cola

    // buffer lleno -> drop
    if (txBuffer.getLength() >= bufferSize) {
      delete pkt; 
      return;
    }

    // encolo (en el buffer) el pkt si no esta lleno el buffer 
    txBuffer.insert(pkt);
    txBufferSizeVector.record(txBuffer.getLength());

    // hay lugar en la ventana? 
    if (!sendDataEvent->isScheduled()) {
      scheduleAt(simTime(), sendDataEvent);
    }
    return;
  }

  if (msg->getArrivalGate() == gate("toOut$i")) { //ack (feedback) desde la red
    cPacket *ack = check_and_cast<cPacket *>(msg);

    // pkt llega a destino: baja el inflight
    if (inFlight > 0) {
      inFlight-=1; //en Rx venian de a 2 los pkt ---si cambiamos lo debemos cambiar a este tmb
      if (inFlight < 0) inFlight = 0;
      inFlightVector.record(inFlight);
    }

    rwnd = (int)ack->par("rwnd").longValue(); //actualizo la rwnd

    // CONTROL DE CONGESTION (AIMD-> additive increase, multiplicative decrease(filminas))
    bool ecn = ack->hasPar("ecn") && ack->par("ecn").boolValue();
    if (ecn) { //congestion en la red: bajo a la mitad la cwnd
      cwnd = std::max(1.0, cwnd / 1.05);
    } else { //no hay congestion, subo la cwnd
      cwnd += 1.0 / cwnd;
    }
    cwndVector.record(cwnd);

    delete ack;

    // mandar paquetes retrasados
    if (!sendDataEvent->isScheduled()) {
      scheduleAt(simTime(), sendDataEvent);
    }
    return;
  }

  // temporizador de envio ---
  if (msg == sendDataEvent) {
    // "Mientras haya datos para mandar Y la cantidad en vuelo sea menor a la ventana efectiva"
    double effectiveWindow = std::min((double)rwnd, cwnd);
    effectiveWindowVector.record(effectiveWindow);
    while (!txBuffer.isEmpty() && (inFlight < std::min((double)rwnd, cwnd))) {

      cChannel *channel = gate("toOut$o")->findTransmissionChannel();
      // si el canal de salida hacia Queue esta ocupado transmitiendo el
      // paquete anterior, suspendo el bucle y programamos el reintento para cuando se libere
      if (channel && channel->isBusy()) {
        scheduleAt(channel->getTransmissionFinishTime(), sendDataEvent);
        return;
      }

      // pop el paquete del buffer y lo mando a la red
      cPacket *pkt = check_and_cast<cPacket *>(txBuffer.pop());
      pkt->setKind(1); // DATA = 1

      send(pkt, "toOut$o");

      inFlight++; //sale en vuelo, todavia no recibio ack
      inFlightVector.record(inFlight);
      txBufferSizeVector.record(txBuffer.getLength());
    }
    return;
  }
}

#endif
