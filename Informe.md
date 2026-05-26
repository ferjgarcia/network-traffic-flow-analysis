# Análisis del Control de Flujo y Congestión en Capas de Transporte mediante Simulación de Eventos Discretos

## Integrantes

- Barraud Emma
- Castillo Agustín
- Garcia Fernando Javier 
- Ríos Lautaro Julián 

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


# Parte 2 del laboratorio de redes y sistemas distribuidos

---

Este trabajo analiza el diseño, implementación y evaluación de un protocolo de transporte extremo a extremo inspirado en mecanismos de ventana (*window-based*) para mitigar los problemas de control de flujo y congestión en redes saturadas. Utilizando el simulador de eventos discretos OMNeT++, se evalúa el comportamiento del sistema bajo escenarios con cuellos de botella localizados en el receptor (Caso 1) y en el núcleo de la red (Caso 2). La solución propuesta regula el envío de tráfico mediante dos mecanismos simultáneos: por un lado, utiliza la ventana del receptor (rwnd) para no saturar al nodo de destino; por el otro, gestiona una ventana de congestión (cwnd) para proteger los enlaces de la red. Esta última se ajusta dinámicamente mediante la estrategia AIMD (incremento aditivo y decremento multiplicativo), la cual reduce la tasa de envío a la mitad al recibir alertas explícitas de congestión (ECN) desde los enrutadores intermedios. Los resultados experimentales demuestran una reducción drástica de las pérdidas por desbordamiento de buffer (*buffer overflow*), discutiendo el compromiso (*trade-off*) entre la utilización del canal, las oscilaciones y el retraso extremo a extremo inducido.

---

En el diseño de arquitecturas de red, la capa de transporte debe garantizar dos propiedades fundamentales para preservar la estabilidad del sistema: el **control de flujo**, que previene la saturación del buffer del receptor por parte de un emisor veloz, y el **control de congestión**, que evita el colapso de los recursos internos de la red compartido por múltiples flujos aggregated. Trabajos clásicos en el área, como los esquemas de Van Jacobson (1988) para TCP Tahoe/Reno, demostraron la viabilidad de inferir el estado de la red a partir de pérdidas de paquetes. Alternativamente, Ramakrishnan y Floyd (1999) introdujeron la Notificación Explícita de Congestión (ECN), permitiendo a los enrutadores alertar de manera temprana antes de que ocurra un descarte.

En la entrega previa de este estudio, se caracterizó un sistema de transmisión sin control donde el intervalo de generación exponencial (gi = 0.1 s) inducía una tasa superior a la capacidad de procesamiento de los cuellos de botella. El análisis demostró que el **Caso 1** (enlace restrictivo en la recepción a 0.5 Mbps) deviene en un problema puro de control de flujo, saturando el buffer receptor a su máxima capacidad (200 paquetes). Por otro lado, el **Caso 2** (enlace intermedio a 0.5 Mbps) satura la cola intermedia de la red (Queue), configurando un escenario de congestión generalizada con pérdidas recurrentes. Es asi que en este informe implementamod y analizamos en equipo un protocolo basado en ventanas con el objetivo de optimizar la entrega de paquetes de manera reactiva.

---

La arquitectura propuesta se implementa principalmente sobre los módulos `TransportTx` y `TransportRx` empleando simulación de eventos discretos.

La regulación de la inyección de tráfico se modela mediante tres variables de estado críticas en la capa de transmisión:

### Implementación de Variables de Ventana

* **rwnd (Receiver Window):** Entero que mapea dinámicamente la capacidad disponible en el buffer del receptor (`nodeRx.transport`). En cada acuse de recibo (ACK) recibido, el receptor actualiza este campo de manera proporcional a su espacio libre actual.
* **cwnd (Congestion Window):** Variable de punto flotante que estima la capacidad de transporte de la red. Inicializada en un estado basal de 2.0 (Slow Start simplificado), evoluciona de manera dinámica según las condiciones de la red.
* **effectiveWindow (Ventana Efectiva):** Límite matemático superior que restringe la cantidad total de paquetes en tránsito. Se calcula en tiempo de ejecución mediante la intersección restrictiva de ambas ventanas:

**effectiveWindow = min(rwnd, cwnd)**


### Semántica del Mensaje de Feedback

La información de control viaja multiplexada en paquetes de retroalimentación de tamaño mínimo hacia el transmisor a través del canal de retorno (`feedbackQueue`), transmitidos a una tasa fija de 1 Mbps. El paquete de feedback encapsula dos parámetros esenciales:

1. **Parámetro `rwnd`:** Un valor entero extraído mediante `ack->par("rwnd").longValue()` que notifica el estado del almacenamiento del receptor.
2. **Bit/Parámetro `ecn`:** Una bandera booleana (`ack->par("ecn").boolValue()`) inyectada de forma reactiva por la cola de la red o el receptor al detectar que la ocupación local supera un umbral crítico.

### 2.3. Condición de Transmisión del Emisor

El emisor implementa un modelo de transmisión gobernado por eventos mediante un temporizador autoprogramado denominado `sendDataEvent`. El bucle de transmisión extrae paquetes del buffer interno `txBuffer` y los inyecta en el canal si y solo si se cumple la siguiente condición invariante:


**inFlight < min(rwnd, cwnd)**

Donde inFlight representa el contador de paquetes actualmente en tránsito sin confirmación. Si la condición es verdadera, el emisor transmite el paquete e incrementa inFlight en uno. Si el canal físico se encuentra ocupado (`channel->isBusy()`), el emisor suspende el bucle e induce una postergación programada exacta al tiempo de finalización de la transmisión física actual (`channel->getTransmissionFinishTime()`).

### Detección y Dinámica de la Ventana de Congestión (AIMD)

La congestión en el núcleo de la red es señalizada mediante el bit `ecn`. El emisor procesa de manera asincrónica la llegada de cada acuse de recibo y adapta la variable de control cwnd siguiendo las directrices de un algoritmo de incremento aditivo y decremento multiplicativo (AIMD):

* **Ante Ausencia de Congestión (\neg ecn):** El sistema asume ancho de banda disponible e incrementa la ventana de manera aditiva por cada RTT, modelado a nivel de paquete como:

**cwnd = cwnd + 1.0/cwnd**


* **Ante Presencia de Congestión (ecn):** El sistema ejecuta un retroceso inmediato aplicando un decremento multiplicativo controlado por el factor de penalización dec configurado en el archivo `.ini`:

**cwnd = max(1.0, cwnd / dec)**


---

## Evaluación Experimental y Resultados

### Caso 1: Mitigación del Cuello de Botella en el Receptor (Control de Flujo)

Al activar el mecanismo basado en ventanas en el escenario con restricción en el receptor (Caso 1), el sistema pasa a estar regulado de forma estricta por la ventana de recepción (rwnd). El comportamiento del protocolo diseñado varía drásticamente según la tasa de inyección de tráfico de la aplicación y se analiza en contraste con el sistema base a continuación:

- Escenario bajo Alta Carga de Tráfico (gi=0.1 s)

#### Figura 1
![Caso1 parte1](media/Caso1gi=0.1.png)

#### Figura 2
![Caso 1 - Después de la Implementación gi 0.1](media/Caso1-gi=0.1-run0_automatico.png)

Análisis Comparativo (Antes vs. Después gi=0.1): En el escenario original sin control (Figura 1), el buffer del receptor (nodeRx.rxBuffer) sufría un llenado lineal acelerado desde el inicio de la simulación hasta saturarse por completo en su capacidad límite de 200 paquetes, transformando al nodo en un sumidero de descartes masivos.
Al implementar el protocolo de ventana extrema (Figura 2), se observa un cambio estructural absoluto: el emisor monitoriza el espacio libre del destino y frena la inyección de datos cuando la capacidad crítica es alcanzada. Como consecuencia directa, la cola del receptor (curva verde) ya no colapsa, sino que se estabiliza oscilando en márgenes mínimos y seguros. Toda la carga transitoria de paquetes generados que el sumidero no puede procesar a tiempo es absorbida de manera segura en el origen por el txBuffer (curva azul), reduciendo la tasa de pérdidas en el receptor a cero.

Métricas Cuantitativas del Escenario Actual (gi=0.1) (Figura 2):

Paquetes Generados Totales: 1979

Paquetes Entregados con Éxito: 998

Delay Promedio: 49.741569 s

Delay Máximo: 99.095849 s

- Escenario bajo Baja Carga de Tráfico (gi=1.0 s)

#### Figura 3
![Caso1 gi 1.0](media/Caso1-gi=1.0-run0_automatico.png)

Análisis Comparativo (gi=0.1 vs. gi=1.0):Al espaciar la generación de paquetes a 1 segundo (Figura 3), la tasa de inyección de tráfico se reduce drásticamente, mapeando un escenario sub-saturado donde la demanda es inferior a la capacidad física del canal y del sumidero. Al contrastarlo con el caso de carga alta ((gi=0.1),Figura 2), se observa que los buffers ya no sufren acumulaciones sostenidas.Es fundamental destacar un fenómeno visible en las curvas de ocupación: los buffers no se mantienen en un cero absoluto matemático continuo, sino que muestran pulsos transitorios intermitentes que rozan la unidad (valores de ~0.9 paquetes). Esto responde a la naturaleza discreta de la simulación: representa el instante exacto en que un paquete arriba al buffer y permanece allí por un tiempo muy pequeña de tiempo antes de ser consumido de inmediato por el módulo siguiente. Dado que el sistema procesa el tráfico de forma inmediata, las variables de control no se activan: el receptor nunca reduce la ventana rwnd y la ventana de congestión (cwnd, curva morada) escala libremente de manera lineal. Esto resulta en un entorno de transmisión ideal, con 218 paquetes generados y 217 entregados, estabilizando el retraso promedio en un valor basal mínimo de 0.427825s, el cual representa puramente el tiempo físico de propagación y transmisión de los enlaces, libre de demoras por colas de espera.

### Caso 2: Mitigación del Cuello de Botella en la Red (Control de Congestión)

En el escenario donde el enlace intermedio actúa como cuello de botella, la estabilidad de la red depende de la señalización adaptativa mediante marcas explícitas de congestión (ECN) y la respuesta del algoritmo AIMD en el emisor.
A. Escenario bajo Alta Carga de Tráfico (gi=0.1 s)

#### Figura 4
![Caso2-Parte-1 gi 0.1](media/Caso2gi=0.1.png)

#### Figura 5
![Caso2-Parte-1 Ocupacion](media/queue_ocuppancy.png)

#### Figura 6
![Caso2-Parte-2 gi 0.1](media/Caso2-gi=0.1-run0_automatico.png)


Análisis Comparativo (Antes vs. Despues de la implementacion):
En las simulaciones base sin control (Figuras 4 y 5), el enrutador intermedio (Network.queue) colapsaba inmediatamente debido a que la tasa de arribos de paquetes (1 Mbps) duplicaba su capacidad de salida (0.5 Mbps). El buffer de la red permanecía saturado al 100% de su capacidad (200 paquetes), descartando cualquier excedente por overflow.
Al evaluar el sistema con el nuevo lazo cerrado (Figura 6), la dinámica se modifica por completo. Los primeros paquetes de la ráfaga comienzan a inflar la cola intermedio, pero el enrutador marca los bits ECN alertando del tránsito pesado. Al retornar estas marcas por la feedbackQueue (la cual opera con carga nula y tránsito inmediato), el emisor ejecuta un recorte multiplicativo reduciendo la ventana de congestión (cwnd, curva morada) a la mitad. Este achique detiene momentáneamente los envíos y provoca el vaciado parcial de la cola intermedia (queue, curva naranja). Cuando la congestión cede, el emisor vuelve a incrementar la ventana de forma lineal hasta registrar una nueva alerta, dando lugar al clásico patrón estable en "serrucho" de TCP y protegiendo los buffers internos de pérdidas.

Métricas Cuantitativas del Escenario Actual (gi=0.1):

Paquetes Generados Totales: 1979

Paquetes Entregados con Éxito: 998

Delay Promedio: 49.741569 s

Delay Máximo: 99.095849 s

- Escenario bajo Baja Carga de Tráfico (gi=1.0 s)

#### Figura 7
![Caso2 gi 1.0](media/Caso2-gi=1.0-run0_automatico.png)

Análisis Comparativo (gi=0.1 vs. gi=1.0):
Al igual que en el control de flujo, la reducción de la tasa de inyección a un paquete por segundo (Figura 7) elimina la necesidad de activar los mecanismos de mitigación del protocolo. Como la tasa de tráfico no supera el ancho de banda del cuello de botella troncal (0.5 Mbps), la cola del router se mantiene en cero paquetes de ocupación durante toda la experiencia. Al no existir tramos saturados, no se generan marcas ECN y la curva morada de cwnd crece de forma monótona ascendente. Las estadísticas cuantitativas igualan el estado basal óptimo del Caso 1, asegurando un delay promedio de 0.427825 s.

## Escenario de Competición

El escenario de Competición plantea el desafío más complejo de la evaluación: una restricción concurrente y simultánea tanto en el núcleo de la red (0.5 Mbps) como en el nodo receptor (0.5 Mbps).

### Comando exacto de ejecución:
```bash
./lab3-kickstarter -u Cmdenv -c Competicion
```

#### Figura 8
![Competicion](media/Competicion-run0_automatico.png)

Análisis de Convergencia del Escenario Definitivo:
La ejecución del algoritmo final bajo las métricas oficiales demuestra una sincronización robusta ante el doble cuello de botella. Al inspeccionar de forma analítica las tres gráficas de la Figura 8, se verifican las siguientes conclusiones de diseño:

Dinámica de Ocupación de Buffers (Gráfica Superior): La cola intermedia de la red (queue, curva naranja) logra mantenerse estabilizada y en constante fluctuación lejos de su zona crítica de desborde (200 paquetes). Paralelamente, la cola de mensajería de retorno (feedbackQueue) opera limpia con carga nula, garantizando el arribo inmediato de los paquetes de realimentación. Toda la presión del tráfico excedente es retenida y ordenada en el extremo origen por la curva azul de txBuffer.

Evolución Temporal de la Ventana (Gráfica Inferior): La curva morada de la cwnd modela a la perfección los ciclos de incremento lineal y decremento multiplicativo disparados por el arribo de marcas ECN. Este control dinámico limita con precisión el volumen de datos en vuelo (in-flight data), impidiendo la congestión destructiva.

Comportamiento del Retardo (Gráfica Central): La curva verde muestra que el retraso extremo a extremo interrumpe el crecimiento lineal infinito de los casos sin control y se estabiliza. Si bien el retardo máximo acumulado alcanza los 99.195849 s, este fenómeno no responde a ineficiencias o pérdidas en la infraestructura, sino al tiempo que los paquetes pasan almacenados secuencialmente de forma segura dentro del buffer del emisor antes de ser transmitidos al canal físico. En redes de datos, desplazar las colas desde los routers intermedios hacia los extremos es el indicador principal de un protocolo de transporte exitoso.

Métricas Globales de la Competición:

Paquetes Generados Totales: 1979

Paquetes Entregados al Sink: 998

Delay Promedio del Sistema: 49.841569 s

Delay Máximo Alcanzado: 99.195849 s


## Competición

Comando utilizado:

bash
make clean && make
./lab3-kickstarter -u Cmdenv -c Competicion


| Grupo | goodput (pkt/s) | lossRate (%) | avgDelay (s) | stability (pkt) |
|-------|-----------------|--------------|--------------|-----------------|
| g02   | 4.99            | 0.0          | 49.84        | 0.876           |

La estabilidad se calculó como el desvío estándar de la variable effectiveWindow
registrada durante los 200 s de simulación.

---

### Análisis de Logros y Eliminación de Pérdidas

El principal logro de la arquitectura implementada es la **eliminación total de la pérdida de paquetes por desbordamiento de buffer** en los nodos intermedios y receptores en los escenarios de prueba. El sistema transfiere el costo del almacenamiento hacia el extremo emisor (`txBuffer`), que cuenta con una capacidad sobredimensionada en el archivo de configuración (2,000,000 de bytes), transformando los descartes de red destructivos en colas de espera controladas en el origen.

### Costo de la Solución e Ineficiencias Inherentes

La robustez del protocolo introduce penalizaciones de rendimiento obligadas por la teoría de colas y el control de transporte:

**Retraso Extremo a Extremo Elevado (Delay):** Al retener los paquetes en el buffer del emisor en lugar de descartarlos, el tiempo de residencia total en el sistema escala de manera lineal en la fase transitoria, alcanzando promedios cercanos a los 49.89 sen competición. Esto representa el clásico dilema de *Bufferbloat*.


### Limitaciones de Diseño y Mejoras Propuestas

El protocolo presenta limitaciones estructurales que restringen su despliegue en redes reales de alta velocidad:

* **Falta de Mecanismo de Recuperación ante Pérdidas Reales:** El diseño asume un canal físico ideal libre de ruidos (sin pérdidas por interferencia o errores de bit). Si un paquete se perdiera por causas físicas, el contador inFlight se desincronizaría de manera permanente en el estado actual, congelando la transmisión al no disponer de temporizadores de retransmisión (*Retransmission Timeouts - RTO*) ni mecanismos de confirmación selectiva (SACK).
* **Sensibilidad a la Tasa de Feedback:** El retraso en el canal inverso provocado por la capacidad de `feedbackQueue` altera el lazo de control cerrado del emisor. Si las notificaciones de congestión tardan en retornar, el emisor continuará incrementando la ventana de forma aditiva en un entorno ya congestionado, desfasando la respuesta adaptativa.

**Mejoras propuestas:**

1. Implementación de una fase de **Fast Recovery** y **Fast Retransmit** mediante el rastreo de ACKs duplicados en el emisor.
2. Adopción de un algoritmo de incremento/decremento basado en estimaciones de retraso (*Delay-based* como TCP Vegas o BBR) en lugar de eventos de pérdida o marcado explícito, desacoplando la tasa de envío del llenado físico de los buffers intermedios y reduciendo el retardo extremo a extremo de la simulación.

## Uso de herramientas de Inteligencia Artificial

En el desarrollo de este laboratorio, empleamos herramientas de Inteligencia Artificial (Gemini, ChatGPT y Claude) enfocadas como herramientas de asistencia técnica y consulta rápida.

Los usos específicos que les dimos fueron:

* *Comprensión teórica y conceptual:* Utilizamos la IA para clarificar conceptos que, si bien son intuitivos en la teoría, generan confusión al momento de implementarlos en código (por ejemplo, la distinción y cálculo de las ventanas rwnd y cwnd). Esto nos permitió obtener explicaciones rápidas y puntuales en vez de realizar búsquedas extensas en la web, optimizando el tiempo de desarrollo.
* *Resolución de bloqueos de código:* En situaciones donde el análisis grupal y la consulta de foros (como StackOverflow o Reddit) no fueron suficientes para resolver un problema, recurrimos a proporcionar contexto y fragmentos de código a la IA para identificar errores lógicos o de sintaxis que estábamos pasando por alto.
* *Formato del informe:* El contenido intelectual y la redacción del informe fueron realizados íntegramente por el grupo. La IA se utilizó únicamente en la etapa final como herramienta de formato para convertir nuestro texto plano a la sintaxis correcta de Markdown (asignación de jerarquía de títulos, formato de código y negritas).

*Validación de las respuestas:*
Las sugerencias brindadas por las herramientas de IA fueron validadas de tres maneras: comprobación empírica (verificando que el código sugerido efectivamente compilara y produjera el comportamiento esperado en la simulación de OMNeT++), respaldo mediante la teoría vista en la materia, y finalmente, mediante revisión y consenso grupal antes de integrar cualquier cambio al repositorio final.

---

## Referencias

* Van Jacobson (1988). Congestion Avoidance and Control. Disponible en formato digital abierto a través del repositorio técnico de la Universidad de California en Berkeley:  Lawrence Berkeley National Laboratory. (Fecha de consulta: mayo de 2026).
* K. Ramakrishnan y S. Floyd (1999). A Proposal to add Explicit Congestion Notification (ECN) to IP. RFC 2481, publicado por la Internet Engineering Task Force (IETF). Disponible para lectura interactiva en: IETF Datatracker - RFC 2481. (Fecha de consulta: mayo de 2026).
* Kurose, J. F. and Ross, K. W. Computer Networking - A Top Down Approach. 7th Edition, Pearson, 2017.
* OMNeT++ Discrete Event Simulator. *User Guide and Core Library Documentation*. Capture date: May 2026.
