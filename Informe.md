# INFORME ENTREGA PARCIAL
## Pregunta 1: ¿Qué diferencias observan entre el Caso 1 y el Caso 2?
Podemos observar que en el grafico del caso 1 tenemos
![Caso 1 con generationInterval = 0.1](media/Caso1gi=0.1.png)
Esto pasa por que tenemos que el emisor envía cada 100 ms un paquete, el fenómeno que causa es la saturación del buffer receptor, ya que no puede procesar los paquetes que el emisor (NodeTx con buffer txBuffer) envía

Para el caso 2 tenemos
![Caso 2 con generationInterval = 0.1](media/Caso2gi=0.1.png)
Tenemos que el fenomeno es el mismo, pero en en vez de que se sature el buffer del receptor, se satura el buffer de Queue, que seria el router intermedio por dónde se envian los paquetes, ocasionando asi perdidas del mismo.
El fenómeno es el mismo pero el lugar donde ocurre es distinto 


## Pregunta 2: ¿Cuál es la fuente limitante en cada caso?

**Caso 1: \"Cuello de botella en el receptor\"**

```ini
[General]
Network.txToQueueDatarate = 1Mbps
Network.queueToRxDatarate = 1Mbps
Network.nodeRx.rxToSinkDatarate = 0.5Mbps
```

La fuente limitante es el receptor (rxBuffer), es donde podemos ver la
mayor acumulación de paquetes. Vemos que ocurre por que la tasa de
recepción del receptor es menor(0.5Mbps) a la tasa de transmisión de la
cola intermedia (queue, 1Mbps), entonces los paquetes llegan al receptor
más rápido de lo que este lo puede procesar, y se acumulan generando
congestión en rxbuffer. (Problema de flujo)

![Ocupacion de rxbuffer](media/rxbuffer_ocuppancy.png)

Con gi = 0.1, podemos ver bien este comportamiento, donde se alcanza una
ocupación de 200 paquetes y el buffer queda saturado. Y con gi = 0.2, la
ocupación es elevada pero hay una reducción hacia el final de la
simulación

Para valores mayores de generación, la ocupación disminuye, lo que nos
dice que el mecanismo de control reduce el flujo del tráfico y logra
reducir la congestión en el receptor.

Particularmente, con los gis más altos, podemos ver picos temporales de
ocupación (con 3 paquetes), pero no llega a una acumulación constante.

**CASO 2: \"Cuello de botella en la red\"**

```ini
[General]
Network.txToQueueDatarate = 1Mbps
Network.queueToRxDatarate = 0.5Mbps
Network.nodeRx.rxToSinkDatarate = 1Mbps
```

Y en el caso 2, la fuente limitante de la red es la cola intermedia
queue (la red, el enlace entre la cola y el receptor). El enlace
queueToRx es de 0.5Mbs, pero el de la entrada a la cola es de 1Mbps.
Entonces los paquetes llegan a la cola más rápido de lo que pueden ser
transmitidos al receptor, y genera acumulación y congestión en la red.
(Problema de congestion)

![Ocupacion de queue](media/queue_ocuppancy.png)

Los gráficos de ocupación muestran esto:

En gi= 0.1, la cola intermedia alcanza 200 paquetes y queda saturado el
resto de la simulación. Podemos observar esta alta congestión en el
enlace intermedio.

Con gi = 0.2, vemos un pico en la ocupación, pero una reducción gradual
hasta el final de la ocupación.

En cambio para los gis más altos, la ocupación de la cola queda baja
(con picos de hasta 3 paquetes), entonces vemos que el sistema logra
regular el flujo del tráfico, evitando saturar el enlace limitante (en
este caso el de la cola intermedia)


## Pregunta 3: ¿En qué caso se observa un problema de control de flujo y en cuál uno de control de congestión?
Definiciones importantes:
• **Control de flujo**: evita que el transmisor sature al receptor.
• **Control de congestión**: evita que el tráfico agregado sature recursos de la red.

### Caso 1: 
Se observa un problema de control de flujo.
Este se encarga de que el Generator no sature al Sink en este caso, pero vemos que sucede lo contrario en la simulación.
El receptor no es capaz de deshacerse de los paquetes lo suficientemente rápido, ya que el emisor le envía a una mayor velocidad de la que él puede manejar sin acumular y perder paquetes a largo plazo. Queue no impone restricciones notables en este caso.

### Caso 2 
Tenemos el otro problema, control de congestión.
El control de congestión en nuestro caso intentaría que la Queue intermedia no se sature.
Pero observamos claramente que hay un problema con esto.
Acá el emisor y el receptor no presentan dificultades notables, pero lo que si nos genera el problema es la Queue. La red y su cola están congestionadas y son problemáticas a pesar de que el emisor y receptor están bien.

## Pregunta 4: ¿Qué evidencia experimental usan para sostener esa conclusión?
La conclusión se sostiene mediante la observación directa de los vectores de ocupación de buffers (bufferSize) generados en OMNeT++:
### Evidencia Caso 1:
 Las métricas muestran que el buffer nodeRx.rxBuffer alcanza su capacidad máxima de 200 paquetes, manteniéndose en estado de saturación constante. Simultáneamente, la ocupación en Network.queue permanece en valores mínimos (~1 paquete), descartando problemas en el tránsito.
### Evidencia Caso 2:
 En este escenario, el gráfico de Network.queue exhibe un crecimiento lineal hasta saturar el límite de 200 paquetes. Por el contrario, el buffer del receptor (nodeRx.rxBuffer) se mantiene prácticamente vacío, ya que recibe los paquetes a una tasa ya limitada por el cuello de botella previo.
En ambos casos, el gráfico de Delay muestra un crecimiento sostenido durante la fase transitoria de llenado de buffers, estabilizándose una vez que el sistema comienza a descartar paquetes por desbordamiento (overflow).
