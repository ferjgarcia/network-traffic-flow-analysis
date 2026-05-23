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
    parameters:
        double rxToSinkDatarate @unit(bps) = default(1Mbps);       // Rx -> Sink (Cuanto tarda)
    gates:
        inout in;
    submodules:
        transport: TransportRx; // Módulo con el buffer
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
    double rxToFeedbackQueueDatarate @unit(bps) = default(1Mbps);       // Tx -> Queue  (Cuanto tarda)
    double feedbackDatarate @unit(bps) = default(1Mbps);       // Queue -> Rx  (Cuanto tarda)

    submodules:
        nodeTx: NodeTx;
        feedbackQueue: Queue;
        queue: Queue;
        nodeRx: NodeRx;
    connections:
        nodeTx.out$o --> { datarate = parent.txToQueueDatarate; delay = parent.linkDelay; } --> queue.in;
        queue.out --> { datarate = parent.queueToRxDatarate; delay = parent.linkDelay; } --> nodeRx.in$i;

        nodeRx.in$o --> { datarate = parent.rxToFeedbackQueueDatarate; delay = parent.linkDelay; } --> feedbackQueue.in;
        feedbackQueue.out --> { datarate = parent.feedbackDatarate; delay = parent.linkDelay; } --> nodeTx.out$i;
}
