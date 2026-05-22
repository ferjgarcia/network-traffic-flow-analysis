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

simple TransportRx
{
    submodules:
        rxBuffer: Queue {   // Buffer
            @display("p=70,50");
        }
    gates:
        output toApp;
        inout toOut;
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
        inout in;
    submodules:
        transport: TransportRx;
        sink: Sink {
            @display("p=70,140");
        }
    connections:
        in <--> transport.toOut;
        transport.toApp --> { datarate = parent.rxToSinkDatarate; } --> sink.in;
}

network Network
{
    double txToQueueDatarate @unit(bps) = default(1Mbps);       // Tx -> Queue  (Cuanto tarda)
    double queueToRxDatarate @unit(bps) = default(1Mbps);       // Queue -> Rx  (Cuanto tarda)
    double linkDelay @unit(s) = default(100us);
    submodules:
        nodeTx: NodeTx;
        feedbackQueue: Queue;
        queue: Queue;
        nodeRx: NodeRx;
    connections:
        nodeTx.out --> { datarate = parent.txToQueueDatarate; delay = parent.linkDelay; } --> queue.in;
        nodeRx.in$o --> { datarate = 1Mbps; delay = 100us; } --> feedbackQueue.in;
        feedbackQueue.out --> { datarate = 1Mbps; delay = 100us; } --> nodeTx.out$i;
}
