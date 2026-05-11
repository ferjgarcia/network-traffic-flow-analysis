# INFORME ENTREGA PARCIAL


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
