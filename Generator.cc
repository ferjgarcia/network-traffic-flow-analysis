#ifndef GENERATOR
#define GENERATOR

#include <string.h>
#include <omnetpp.h>

#include "paquet_defs.h"

using namespace omnetpp;

class Generator : public cSimpleModule {
private:
    cMessage *sendMsgEvent;
    cStdDev transmissionStats;
    cOutVector packetGenVector;
public:
    Generator();
    virtual ~Generator();
protected:
    virtual void initialize();
    virtual void finish();
    virtual void handleMessage(cMessage *msg);
};
Define_Module(Generator);

Generator::Generator() {
    sendMsgEvent = NULL;        // Que son estos events y por que son NULL?

}

Generator::~Generator() {
    cancelAndDelete(sendMsgEvent);
}

cOutVector packetGenVector;

void Generator::initialize() {
    transmissionStats.setName("TotalTransmissions");    // Para registrar las estadísticas de transimisión
    packetGenVector.setName("packetGen");               //para registrar la cantidad de paquetes generados
    // create the send packet
    sendMsgEvent = new cMessage("sendEvent");           // Crear el evento
    // schedule the first event at random time
    scheduleAt(par("generationInterval"), sendMsgEvent);// Cuando ocurre el evento
}

void Generator::finish() {
}

void Generator::handleMessage(cMessage *msg) {

    // create new packet
    cPacket *pkt = new cPacket("packet");       // creamos un paquete real
    pkt->setByteLength(par("packetByteSize"));  // le asignamos el tamanio en bytes
    pkt->setKind(DATA);                            //Paquete de datos
    // send to the output
    send(pkt, "out");       // Lo enviamos por el Out, es decir: Generator -> TxBuffer

    packetGenVector.record(1);

    // compute the new departure time
    simtime_t departureTime = simTime() + par("generationInterval");
    // schedule the new packet generation
    scheduleAt(departureTime, sendMsgEvent);
}

#endif /* GENERATOR */
