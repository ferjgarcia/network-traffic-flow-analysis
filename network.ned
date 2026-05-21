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

simple TransportTx
{
    parameters:
        int bufferSize;
    gates:
        input toApp;
        inout toOut;
}

simple TransportRx
{
    parameters:
        int bufferSize;
    gates:
        output toApp;
        inout toOut;
}

module NodeTx
{
    gates:
        inout out;
    submodules:
        gen: Generator;
        transport: TransportTx;
    connections:
        gen.out --> transport.toApp;
        transport.toOut <--> out;
}
module NodeRx
{
    gates:
        inout in;
    submodules:
        transport: TransportRx;
        sink: Sink;
    connections:
        in <--> transport.toOut;
        transport.toApp --> sink.in;
}

network Network
{
    double txToQueueDatarate @unit(bps) = default(1Mbps);       // Tx -> Queue  (Cuanto tarda)
    double queueToRxDatarate @unit(bps) = default(1Mbps);       // Queue -> Rx  (Cuanto tarda)
    double linkDelay @unit(s) = default(100us);
    submodules:
        nodeTx: NodeTx;
        queue: Queue;
        feedbackQueue: Queue;
        nodeRx: NodeRx;
    connections:
        nodeTx.out$o --> { datarate = 1Mbps; delay = 100us; } --> queue.in;
        queue.out --> { datarate = parent.queueToRxDatarate; delay = 100us; } --> nodeRx.in$i;
        
        nodeRx.in$o --> { datarate = 1Mbps; delay = 100us; } --> feedbackQueue.in;
        feedbackQueue.out --> { datarate = 1Mbps; delay = 100us; } --> nodeTx.out$i;
}
