# Laboratorio 3 - Redes

## Integrantes

- Barraud Emma
- Castillo Agustín
- Garcia Fernando Javier 
- Ríos Lautaro Julián 

---

## Requisitos

- Tener instalado **OMNeT++ 6.x**
- Tener clonado este repositorio

Si `omnetpp` no está cargado en el entorno, ejecutar:

```bash
cd ~/omnetpp-6.3.0
source setenv
cd ../redes26lab3g02
```

---

## Ubicación del informe

El informe se encuentra en el directorio raíz del proyecto:

```bash
~/redes26lab3g02
```

Archivo:

```bash
Informe.md
```

---

## Estructura del repositorio

```text
redes26lab3g02/
├── generator.cc
├── Queue.cc
├── Sink.cc
├── TransportTx.cc
├── TransportRx.cc
├── network.ned
├── omnetpp.ini
└── Informe.md
```

---

## Compilación

Se puede compilar de dos maneras:

### Desde terminal

Limpiar y recompilar desde cero:

```bash
make clean && make
```

### Desde la GUI de OMNeT++

Importar el proyecto y compilar desde el IDE.

---

## Ejecución

Ejemplo general:

```bash
cd /ruta/al/proyecto/redes26lab3g02
./lab3-kickstarter -u Cmdenv -c Caso1
```

---

# Parte 1 - Sin control de flujo

Cambiar al tag correspondiente:

```bash
git checkout v0.1-parte1
make clean && make
```

Ejecutar los casos:

### Caso 1

```bash
./lab3-kickstarter -u Cmdenv -c Caso1
```

**Escenario:** cuello de botella en el receptor (`rxBuffer`)

### Caso 2

```bash
./lab3-kickstarter -u Cmdenv -c Caso2
```

**Escenario:** cuello de botella en la red

---

# Parte 2 - Con control por ventanas

Cambiar al tag final:

```bash
git checkout v1.0-final
make clean && make
```

Ejecutar:

### Caso 1

```bash
./lab3-kickstarter -u Cmdenv -c Caso1
```

### Caso 2

```bash
./lab3-kickstarter -u Cmdenv -c Caso2
```

---

## Competición

Configuración oficial (sin modificar parámetros del enunciado):

```bash
./lab3-kickstarter -u Cmdenv -c Competicion
```
La tabla comparativa de resultados de la competición puede consultarse en el informe disponible en el tag:

```bash
v1.1-tablacomp
```

Para acceder:

```bash
git checkout v1.1-tablacomp
```

---

## Tags

| Tag | Descripción |
|-----|------------|
| `v0.1-parte1` | Entrega intermedia (Parte 1) |
| `v1.0-final` | Entrega final (Parte 2 + informe + competición) |
| `v1.1-tablacomp` | Informe actualizado con tabla comparativa de competición |

---

## Notas

- Luego de cambiar de tag, recompilar siempre:

```bash
make clean && make
```

- Si el ejecutable no tiene permisos:

```bash
chmod +x lab3-kickstarter
```
