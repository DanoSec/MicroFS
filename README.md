<h1 align="center">MicroFS</h1>

<p align="center">
  Simulador de un sistema de ficheros simplificado inspirado en EXT
</p>

<p align="center">
  <a href="https://github.com/DanoSec/MicroFS/tree/v1.1.0"><img src="https://img.shields.io/badge/versión-v1.1.0-brightgreen" alt="Versión v1.1.0"></a>
  <img src="https://img.shields.io/badge/lenguaje-C17-00599C?logo=c&logoColor=white" alt="C17">
  <img src="https://img.shields.io/badge/build-GNU%20Make-orange" alt="GNU Make">
  <img src="https://img.shields.io/badge/plataforma-Linux-FCC624?logo=linux&logoColor=black" alt="Linux">
</p>

https://github.com/user-attachments/assets/49655ac1-f4c5-49c4-a61b-2dd42cfe666e

<p align="center">
  <a href="https://youtu.be/QxPxwUVvrlA">
    Vídeo explicativo del proyecto
  </a>
</p>

## Descripción

MicroFS es un simulador de un sistema de ficheros simplificado, desarrollado en **C** e inspirado en la arquitectura de los sistemas de ficheros EXT de Linux.

El objetivo del proyecto es comprender el funcionamiento interno de un sistema de ficheros mediante la manipulación directa de una partición binaria, gestionando sus estructuras, metadatos y bloques de datos.

MicroFS no es un sistema de ficheros EXT real ni requiere montar una partición del sistema operativo: trabaja sobre un fichero binario que representa una partición simulada.

## Características

- Gestión de inodos, bloques de datos y entradas del directorio.
- Inspección del superbloque y los mapas de ocupación (*bytemaps*).
- Lectura, copia, renombrado y eliminación de ficheros.
- Persistencia de las modificaciones en la partición binaria.
- Intérprete de comandos con validación de argumentos y alias de Unix.
- Gestión centralizada de errores mediante códigos de resultado.
- Interfaz interactiva de línea de comandos (CLI), con bienvenida en arte ASCII y secuencias de control ANSI.
- Compilación incremental y automatización de la construcción mediante GNU Make.

## Arquitectura del sistema de ficheros

La partición simulada ocupa **50 KiB**, distribuidos en 100 bloques de 512 bytes.

```mermaid
flowchart LR
    A["Bloque 0<br/>Superbloque"] --- B["Bloque 1<br/>Bytemaps"] --- C["Bloque 2<br/>Inodos"] --- D["Bloque 3<br/>Directorio"] --- E["Bloques 4–99<br/>Datos"]
```

| Bloques | Estructura | Responsabilidad |
| --- | --- | --- |
| 0 | Superbloque | Información global de la partición y contadores de recursos libres. |
| 1 | Bytemaps | Estado de ocupación de los inodos y bloques. |
| 2 | Tabla de inodos | Tamaño de los ficheros e identificadores de sus bloques de datos. |
| 3 | Directorio | Asociación entre nombres de ficheros e inodos. |
| 4–99 | Bloques de datos | Almacenamiento del contenido de los ficheros. |

El modelo dispone de 24 inodos, 20 entradas de directorio y 96 bloques de datos. Cada inodo de fichero puede referenciar hasta siete bloques mediante enlaces directos, lo que permite un tamaño máximo por fichero de **3584 bytes (3,5 KiB)**.

## Compilación y ejecución

### Requisitos

- Entorno Linux con una terminal compatible con secuencias ANSI para visualizar correctamente la interfaz.
- GCC con soporte para C17.
- GNU Make.
- Git, si se desea clonar el repositorio.

### Instalación y arranque

```bash
git clone https://github.com/DanoSec/MicroFS.git
cd MicroFS
make run
```

El programa debe ejecutarse desde el directorio que contiene `microfs.bin`.

### Objetivos del Makefile

| Comando | Descripción |
| --- | --- |
| `make` | Compila y enlaza el programa si es necesario. |
| `make run` | Actualiza el ejecutable y ejecuta MicroFS. |
| `make clean` | Elimina el ejecutable y los ficheros objeto, conservando la partición. |
| `make rebuild` | Limpia y reconstruye completamente el programa. |

El sistema de construcción separa la generación del fichero objeto del enlazado final y utiliza compilación incremental. Se aplican las opciones `-std=c17 -Wall -Wextra -Wpedantic -Wvla -Werror`.

También es posible compilar manualmente sin utilizar Make:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic -Wvla -Werror microfs.c -o microfs
./microfs
```

## Comandos disponibles

| Comando | Alias | Argumentos | Descripción |
| --- | --- | --- | --- |
| `info` | — | — | Muestra la información del superbloque. |
| `bytemaps` | — | — | Muestra los mapas de ocupación de inodos y los primeros 25 bloques. |
| `dir` | `ls` | — | Lista los ficheros, sus tamaños, inodos y bloques. |
| `imprimir` | `cat` | `fichero` | Muestra el contenido de un fichero de texto. |
| `rename` | `mv` | `origen destino` | Renombra un fichero. |
| `copy` | `cp` | `origen destino` | Crea una copia de un fichero. |
| `remove` | `rm` | `fichero` | Elimina un fichero y libera sus recursos. |
| `clear` | `limpiar` | — | Limpia la pantalla de la terminal. |
| `salir` | `exit` | — | Finaliza la ejecución del simulador. |

### Ejemplo de uso

```text
>> ls
>> cat HOLA.txt
>> cp HOLA.txt copia.txt
>> mv copia.txt saludo.txt
>> rm saludo.txt
>> info
>> exit
```

> [!IMPORTANT]
> Las operaciones de modificación se guardan directamente en `microfs.bin`. Si deseas conservar el estado inicial de la partición, realiza una copia de seguridad antes de experimentar.

## Estructura del proyecto

```text
MicroFS/
├── Makefile       # Sistema de construcción mediante GNU Make
├── microfs.c      # Implementación del simulador
├── microfs.h      # Constantes, enumeraciones y estructuras de datos
├── microfs.bin    # Partición binaria simulada
└── README.md      # Documentación del proyecto
```

## Versionado y desarrollo

**Versión estable actual: [v1.1.0](https://github.com/DanoSec/MicroFS/tree/v1.1.0).** El desarrollo técnico de la versión de entrega ha finalizado y las funcionalidades se han probado en Linux.

| Versión | Cambios principales |
| --- | --- |
| [v0.1.0](https://github.com/DanoSec/MicroFS/tree/v0.1.0) | Intérprete de comandos y operaciones de inspección. |
| [v0.2.0](https://github.com/DanoSec/MicroFS/tree/v0.2.0) | Búsqueda, lectura, renombrado, eliminación y copia de ficheros. |
| [v1.0.0](https://github.com/DanoSec/MicroFS/tree/v1.0.0) | Persistencia de los cambios y primera versión completamente funcional. |
| [v1.1.0](https://github.com/DanoSec/MicroFS/tree/v1.1.0) | Mejora de los mensajes de error, interfaz CLI y sistema de construcción. |

El desarrollo se ha organizado mediante Git y GitHub, utilizando `main` para las versiones estables, `develop` para la integración de cambios y ramas específicas para funcionalidades, correcciones, construcción y documentación. Se han utilizado commits descriptivos, merges, pull requests y tags anotados.

## Futuras ampliaciones

Como posible evolución hacia **MicroFS v2.0.0**, se plantean las siguientes mejoras:

- Modularización del código fuente en distintos ficheros C y separación de responsabilidades.
- Incorporación de enlaces indirectos simples, dobles y triples para ampliar la capacidad de direccionamiento de los inodos.

Estas ampliaciones quedan fuera del alcance de la versión actual.

## Contexto académico

Proyecto individual desarrollado como parte de la asignatura de **Sistemas Operativos**, durante el curso académico **2026-2027**, a partir del modelo de sistema de ficheros y del código base proporcionados en la asignatura.

Además de profundizar en la programación de bajo nivel, el proyecto busca aplicar buenas prácticas de desarrollo de software, automatización de la construcción y control de versiones.

**Autor:** Daniel De Castro ([DanoSec](https://github.com/DanoSec))
