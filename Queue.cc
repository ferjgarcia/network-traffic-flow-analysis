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
    endServiceEvent = NULL;     // Inicializamos en Null ya que es un puntero
}

Queue::~Queue() {
    cancelAndDelete(endServiceEvent);
}

void Queue::initialize() {
    buffer.setName("buffer");       // Nombre del buffer
    endServiceEvent = new cMessage("endService");   // Creamos un evento

    bufferSize = par("bufferSize"); // Tamaño del buffer
    droppedPackets = 0; // Contador de paquetes que perdimos

    bufferSizeVector.setName("bufferSize"); // Inicializar los valores
    packetDropVector.setName("packetDrop"); // Inicializar los valores
}

void Queue::finish() {
    recordScalar("Dropped packets", droppedPackets);    // Cuantos paquetes se perdieron
}

void Queue::handleMessage(cMessage *msg) {

    // if msg is signaling an endServiceEvent
    if (msg == endServiceEvent) {
        // if packet in buffer, send next one
        if (!buffer.isEmpty()) {
            // dequeue packet
            cMessage *msg2 = (cMessage *) buffer.pop();     // Elimino el paquete más antiguo
            cPacket *pkt = check_and_cast<cPacket *>(msg2); //  para calcular cuanto tiempo tarda el pkt en la cola - transforma el pakt en un paquete real
            
            // DETECCION DE CONGESTION (ECN)
            // cola intermedia a mas del 80% de su capacidad --cambiable
            if (buffer.getLength() > bufferSize * 0.05) {
                if (!pkt->hasPar("ecn")) {
                    pkt->addPar("ecn") = true; 
                } else {
                    pkt->par("ecn") = true;
                }
            } else {
                if (!pkt->hasPar("ecn")) pkt->addPar("ecn") = false;
            }
            //

            cChannel *channel = gate("out")->findTransmissionChannel();     // Algo con out
            simtime_t serviceTime = (channel != nullptr) ? channel->calculateDuration(pkt) : SIMTIME_ZERO;  // Si se cumple el () entonces se ejecuta el channel->, sino se ejecuta el SIMTIME_ZERO
            // send packet
            send(pkt, "out");
            bufferSizeVector.record(buffer.getLength());
            // start new service
            //serviceTime = par("serviceTime");
            scheduleAt(simTime() + serviceTime, endServiceEvent);   // Cuando empezar de nuevo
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

    if (!endServiceEvent->isScheduled()) {  // Si no está arreglado cuando pase el evento
        scheduleAt(simTime(), endServiceEvent);
    }
}

#endif /* QUEUE */
