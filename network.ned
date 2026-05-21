simple Generator
{
    parameters:
        volatile double generationInterval @mutable; // segundos
        int packetByteSize;                          // bytes
        @display("i=block/source");
    gates:
        output out;
}

simple Queue
{
    parameters:
        volatile double serviceTime; // segundos
        int bufferSize; // Cantidad de paquetes que puede tener
        @display("i=block/queue;q=buffer");
    gates:
        input in;
        output out;
}

simple Sink
{
    parameters:
        @display("i=block/sink");
    gates:
        input in;
}

module NodeTx
{
    gates:
        output out;
    submodules:
        gen: Generator {
            @display("p=70,50");
        }
        txBuffer: Queue {
            @display("p=70,140");
        }
    connections:
        gen.out --> txBuffer.in;
        txBuffer.out --> out;
}

module NodeRx
{
    parameters:
        double rxToSinkDatarate @unit(bps) = default(1Mbps);       // Rx -> Sink (Cuanto tarda)
    gates:
        input in;
    submodules:
        rxBuffer: Queue {
            @display("p=70,50");
        }
        sink: Sink {
            @display("p=70,140");
        }
    connections:
        in --> rxBuffer.in;
        rxBuffer.out --> {datarate = parent.rxToSinkDatarate;} --> sink.in;
}

network Network
{
    double txToQueueDatarate @unit(bps) = default(1Mbps);       // Tx -> Queue  (Cuanto tarda)
    double queueToRxDatarate @unit(bps) = default(1Mbps);       // Queue -> Rx  (Cuanto tarda)
    double linkDelay @unit(s) = default(100us);
    submodules:
        nodeTx: NodeTx;
        queue: Queue;
        nodeRx: NodeRx;
    connections:
        nodeTx.out --> { datarate = parent.txToQueueDatarate; delay = parent.linkDelay; } --> queue.in;
        queue.out --> { datarate = parent.queueToRxDatarate; delay = parent.linkDelay; } --> nodeRx.in;
}
