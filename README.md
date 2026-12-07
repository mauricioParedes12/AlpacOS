# AlpacOS

AlpacOS es el mini sistema operativo que estamos desarrollando para el curso de Sistemas Operativos. El proyecto nos permite llevar a la práctica el arranque de un kernel, la planificación de CPU, los procesos, la sincronización, la memoria y los archivos.

Está escrito en C11 y Assembly de GNU, para x86 de 32 bits (i686). Se ejecuta en QEMU y se puede compilar desde Linux o desde Windows usando Ubuntu en WSL2.

## Versión actual: 1.0.1

La versión 1.0.1 corrige la consulta de salidas largas en la consola VGA: añade historial y desplazamiento con la rueda del ratón PS/2. Mantiene los módulos consolidados en la 1.0.0, incluida la memoria bajo demanda, el reemplazo FIFO/Clock y la comparación de ambos algoritmos con la misma secuencia de accesos.

El objetivo es demostrar los conceptos del curso mediante un sistema funcional. Los procesos ejecutan rutinas compiladas dentro del kernel, los archivos se almacenan en RAM y el respaldo de las páginas reemplazadas también usa RAM. Estos límites se describen al final del documento.

El sistema cuenta con:

- Arranque Multiboot v1, GDT, pila e inicialización del kernel.
- Shell con comandos propios, salida VGA y consola por puerto serie.
- Interrupciones, temporizador PIT, teclado PS/2 y entrada COM1 con búferes.
- Procesos con PCB, hilos con TCB y cambio de contexto.
- Planificación Round Robin por hilos, con un quantum de 10 ticks, aproximadamente 100 ms.
- Mutex, semáforos, colas de espera, suspensión de hilos e hilo inactivo (`idle`).
- Gestión de marcos físicos de 4 KiB y paginación con un directorio de páginas por proceso.
- Reserva de regiones anónimas y asignación de páginas al producirse el primer acceso válido.
- Reemplazo FIFO y Clock por región, recuperación de datos y estadísticas de memoria.
- VFS, RAMFS y hasta cuatro montajes simultáneos, contando la raíz.
- Detección de ciclos de espera entre mutex y una demostración de recuperación de deadlocks.

## Requisitos del miniOS

| Requisito | Implementación | Cómo observarlo |
|---|---|---|
| Kernel y arranque | Multiboot v1, GDT, pila y kernel en C. | Arranque en QEMU, `version` y `modules`. |
| Shell con comandos propios | Intérprete de comandos con entrada por interrupciones. | `help`, `echo`, `uptime`. |
| Procesos y PCB | PID, estado, contadores, espacio de direcciones y terminación. | `spawn`, `ps`, `procmap`, `kill`. |
| Planificación de CPU | Round Robin preventivo por hilo, con quantum de 10 ticks. | `ps` y `threads` mientras hay varios hilos activos. |
| Hilos y sincronización | TCB, contexto y pila por hilo; mutex y semáforos con colas de espera. | `thread` y `threads`; la demostración de contador usa mutex. Los semáforos se usan mediante la API del kernel. |
| Memoria y paginación | Marcos físicos, directorios por proceso, demanda, FIFO y Clock. | `meminfo`, `demanddemo`, `fifodemo`, `clockdemo`, `vmstat`, `vmcompare`. |
| Entrada y salida | VGA, COM1 y teclado PS/2 con búferes e interrupciones de entrada. | Consola e `ioinfo`; `make run-gui` para usar el teclado PS/2. |
| Sistema de archivos virtual | VFS con resolución de rutas y montajes; RAMFS como backend. | `mkdir`, `touch`, `write`, `cat`, `mount`, `umount`, `mounts`. |
| Detección y gestión de deadlocks | Grafo de espera entre mutex, rechazo de ciclos y cancelación de una espera. | `deadlock demo`, `deadlock check`, `deadlock resolve`. |

## Compilar y ejecutar

En Ubuntu, Linux Mint o Ubuntu en WSL2, instala las herramientas:

```bash
sudo apt update
sudo apt install build-essential binutils qemu-system-x86
```

Desde la raíz del repositorio:

```bash
make
make run
```

`make` genera `build/alpacos.elf`. Con `make run`, AlpacOS se usa desde la misma terminal mediante el puerto serie COM1. Para salir de QEMU, pulsa `Ctrl+A`, suelta las teclas y después pulsa `X`.

Para abrir una ventana con pantalla VGA y teclado PS/2:

```bash
make run-gui
```

Esta opción necesita un entorno gráfico disponible. El teclado PS/2 usa la distribución estadounidense (US). La configuración del proyecto ejecuta QEMU con una CPU y 64 MiB de RAM.

### Arrancar desde una ISO

La imagen usa GRUB y arranque BIOS:

```bash
sudo apt install grub-common grub-pc-bin xorriso
make iso
make run-iso
```

La ISO se genera en `build/alpacos.iso`. Para consultar las tareas disponibles, usa `make help`. `make clean` elimina únicamente la carpeta `build/`.

### Consultar la salida anterior en la ventana de QEMU

La consola VGA conserva hasta **1024 líneas anteriores**, además de las 25 líneas de la pantalla activa. Funciona tanto con `make run-gui` como al arrancar la ISO. Haz clic dentro de la ventana para que QEMU capture el ratón y ejecute la entrada sobre la máquina virtual.

| Control | Acción |
|---|---|
| Rueda hacia arriba o hacia abajo | Recorre el historial de tres líneas en tres líneas. |
| RePág / Page Up | Sube hasta 24 líneas. |
| AvPág / Page Down | Baja hasta 24 líneas. |
| Fin / End | Regresa a la salida más reciente. |
| Escribir, borrar o pulsar Enter | Vuelve a la pantalla activa para continuar el comando. |

Puedes ejecutar `help` y subir para leer los comandos que quedaron fuera de la pantalla. Al consultar el historial, el cursor de escritura se oculta y la salida de otros procesos no te devuelve al final. El comando que estabas escribiendo se conserva. Los movimientos y botones del ratón no escriben caracteres en la shell.

El historial es circular: cuando se llena, se descartan las líneas más antiguas. `clear` borra la pantalla y su historial; reiniciar también lo pierde. El controlador utiliza el ratón PS/2 con rueda de QEMU. Si no se detecta una rueda compatible, el arranque lo indica y puedes usar RePág, AvPág y Fin con el teclado PS/2. `ioinfo` muestra los paquetes recibidos por IRQ12. En `make run`, el desplazamiento de la terminal anfitriona depende de esa terminal.

Después de actualizar los fuentes, vuelve a compilar. Para usar la corrección desde una ISO existente, regenera también `build/alpacos.iso` con `make iso`.

## Comandos de la shell

| Comando | Función |
|---|---|
| `help` | Lista los comandos disponibles. |
| `clear` | Limpia la consola. |
| `echo texto` | Muestra el texto indicado. |
| `version` | Muestra la versión y la arquitectura. |
| `uptime` | Muestra los segundos transcurridos desde el arranque del temporizador. |
| `modules` | Resume los módulos implementados. |
| `ioinfo` | Muestra caracteres recibidos/descartados de COM1 y teclado PS/2, y paquetes del ratón PS/2. |
| `meminfo` | Muestra marcos libres, reservas, páginas residentes, respaldo RAM y estadísticas acumuladas. |
| `pagealloc` | Reserva una página de prueba y comprueba su lectura y escritura. |
| `pagefree DIRECCION` | Libera una página reservada con `pagealloc`. |
| `procmap PID` | Muestra el directorio de páginas y el mapeo de la página de datos del proceso. |
| `faultdemo` | Crea un proceso que provoca un fallo de página. |
| `demanddemo` | Reserva cuatro páginas y accede a una por segundo; verifica sus datos. |
| `fifodemo [paginas marcos]` | Demuestra reemplazo FIFO. Por defecto usa seis páginas y tres marcos residentes. |
| `clockdemo [paginas marcos]` | Demuestra Clock o segunda oportunidad. Por defecto usa seis páginas y tres marcos. |
| `vmstat PID` | Muestra reservas, residencia, fallos y estadísticas FIFO/Clock del proceso activo. |
| `vmcompare [marcos]` | Compara FIFO y Clock con cinco páginas y la misma secuencia; admite de uno a cinco marcos, con tres por defecto. |
| `ps` | Lista procesos, estados, cantidad de hilos y contadores de CPU. |
| `threads` | Lista los hilos y muestra los contadores compartidos de la demostración. |
| `spawn nombre` | Crea un proceso de prueba con su primer hilo. |
| `thread PID nombre` | Agrega un hilo al proceso de prueba indicado. |
| `kill PID` | Termina los hilos del proceso, cancela sus esperas y libera sus recursos. |
| `deadlock demo` | Inicia la demostración de espera circular entre dos hilos. |
| `deadlock check` | Muestra las dependencias de espera y comprueba si hay ciclos. |
| `deadlock resolve` | Cancela una espera del ciclo para permitir la recuperación. |
| `ls [/ruta]` | Lista un directorio. Sin argumento, lista `/`. |
| `mkdir /ruta` | Crea un directorio dentro de otro que ya existe. |
| `touch /ruta` | Crea un archivo vacío. |
| `write /ruta texto` | Reemplaza el contenido de un archivo existente. |
| `cat /ruta` | Muestra el contenido de un archivo. |
| `rm /ruta` | Elimina un archivo. |
| `rmdir /ruta` | Elimina un directorio vacío que no esté ocupado por montajes. |
| `mount ramfs /directorio` | Monta una instancia vacía de RAMFS en un directorio existente. |
| `umount /directorio` | Desmonta esa instancia y descarta sus datos. |
| `mounts` | Lista los puntos de montaje y sus sistemas de archivos. |
| `halt` | Detiene AlpacOS. QEMU permanece abierto. |

La shell acepta hasta 127 caracteres por línea y 16 palabras, contando el comando. Separa los argumentos por espacios o tabulaciones; no interpreta comillas, redirecciones ni tuberías.

## Archivos y montajes

Para crear y leer un archivo en el sistema raíz:

```text
mkdir /docs
touch /docs/nota.txt
write /docs/nota.txt Hola desde AlpacOS
cat /docs/nota.txt
ls /docs
```

`write` necesita que el archivo ya exista. Para eliminarlo y borrar el directorio:

```text
rm /docs/nota.txt
rmdir /docs
```

### Probar un montaje

Este ejemplo permite ver la diferencia entre el directorio original y la instancia que se monta sobre él:

```text
mkdir /mnt
touch /mnt/original.txt
write /mnt/original.txt Archivo del sistema raiz
mount ramfs /mnt
ls /mnt
touch /mnt/nuevo.txt
write /mnt/nuevo.txt Archivo del montaje
cat /mnt/nuevo.txt
mounts
umount /mnt
ls /mnt
cat /mnt/original.txt
```

El primer `ls /mnt`, después de montar RAMFS, muestra un directorio vacío. El archivo `original.txt` queda oculto mientras el montaje está activo. Al desmontarlo, vuelve a aparecer con su contenido; `nuevo.txt` se descarta junto con la instancia desmontada.

También se pueden crear montajes dentro de otros montajes. Para desmontar el padre, primero hay que desmontar sus hijos. El VFS impide borrar un punto de montaje activo, borrar un directorio que lo contiene o desmontar `/`.

Cada instancia de RAMFS admite 32 entradas, contando su raíz. Cada archivo guarda hasta 255 bytes de texto; los nombres admiten hasta 23 caracteres y las rutas completas hasta 127. El límite de línea de la shell puede reducir el texto que se escribe en un solo comando.

Las rutas son absolutas, como `/docs/nota.txt`. Los nombres admiten letras ASCII, números, `_`, `-` y `.`. No se aceptan espacios, rutas relativas, los segmentos `.` y `..`, barras consecutivas ni una barra final, salvo en `/`.

## Procesos, hilos y sincronización

Cada proceso tiene un PCB con su PID, estado, contadores y espacio de direcciones. Cada hilo tiene su propio TID, estado, contexto y pila de 8 KiB. Los hilos de un proceso comparten su espacio de direcciones.

El planificador reparte la CPU entre los hilos listos usando Round Robin. El temporizador permite interrumpir un hilo cuando termina su quantum. Los hilos también pueden ceder la CPU, dormir o bloquearse al esperar un recurso. Cuando no hay trabajo disponible, se ejecuta `idle`.

Para probarlo, crea un proceso:

```text
spawn grupo
```

Si el comando devuelve el PID `1`, puedes continuar así. Si devuelve otro número, reemplaza `1` en los comandos:

```text
thread 1 hiloB
thread 1 hiloC
ps
threads
procmap 1
kill 1
```

Los hilos de esta demostración incrementan un contador compartido protegido por un mutex. Se cede la CPU dentro de la sección crítica para que se pueda observar a otros hilos en `BLOCKED` mientras esperan. El contador sigue aumentando hasta terminar el proceso.

El módulo de sincronización también incluye semáforos con colas de espera. Se usan mediante la API del kernel; esta versión no tiene un comando específico para una demostración productor–consumidor.

Hay espacio para ocho procesos en total: el proceso del sistema con PID 0 y hasta siete procesos de trabajo. El límite es de 24 hilos, incluidos los del shell y `idle`, por lo que quedan hasta 22 hilos de trabajo. El PID 0 está protegido frente a `kill`.

Al terminar, los procesos y los hilos pueden seguir apareciendo como `TERMINATED` hasta que se reutilicen sus entradas. Ya no se ejecutan: sus esperas y recursos dinámicos se liberan. La existencia de esos registros no significa que el proceso siga consumiendo marcos privados. Un proceso cuyos hilos están dormidos puede aparecer como `BLOCKED` en `ps`; `threads` muestra el estado más preciso de cada hilo, como `SLEEPING`.

## Memoria y paginación

AlpacOS administra marcos físicos de 4 KiB. Usa el mapa de memoria que entrega Multiboot cuando está disponible; si no lo está, recurre a la información básica de memoria. Reserva las regiones necesarias para el kernel y el arranque, y administra RAM hasta el límite de 64 MiB.

El kernel comparte un mapeo identidad de los primeros 64 MiB, con la página cero ausente para detectar accesos a direcciones nulas. Cada proceso de trabajo tiene su propio directorio de páginas y una página de datos en la dirección virtual `0x40000000`. Esa dirección puede apuntar a marcos físicos distintos en procesos diferentes. `procmap PID` permite observarlo.

### Asignación y liberación explícitas

Para probar la reserva y liberación desde el shell:

```text
meminfo
pagealloc
meminfo
pagefree 0xD0000000
meminfo
```

Usa en `pagefree` la dirección que muestre `pagealloc`. `0xD0000000` es la primera dirección del área de prueba, que tiene espacio para 16 páginas. Al liberar la última página de una tabla, también se libera esa tabla.

### Memoria bajo demanda

Reservar una región establece un rango virtual válido sin asignarle todavía marcos residentes ni tablas nuevas. En el primer acceso, el procesador genera un fallo de página. Si la dirección pertenece a la reserva y el acceso está permitido, el manejador asigna un marco inicializado a cero, actualiza la tabla y reanuda la instrucción. Los siguientes accesos usan el mapeo existente.

```text
demanddemo
```

El comando muestra el PID creado. Consulta `vmstat PID` inmediatamente y de nuevo después de unos cinco segundos, reemplazando `PID` por ese número. La región pasa de cero a cuatro páginas residentes y termina con cuatro fallos atendidos. Al completarse la verificación, el proceso sigue vivo para poder inspeccionarlo; usa `kill PID` para liberar sus recursos.

La reserva de la región no consume marcos residentes, pero crear el proceso sí requiere su directorio, una tabla y la página de datos inicial. La API admite hasta 64 regiones entre todos los procesos y hasta 1024 páginas por región sin reemplazo, sujetas a la memoria física disponible cuando se accede a ellas.

### Reemplazo FIFO y Clock

Las regiones con reemplazo tienen un límite de páginas residentes. Cuando hace falta reutilizar un marco, el gestor guarda los 4 KiB de la víctima en un respaldo del kernel, retira su mapeo y usa el marco para otra página. Un acceso posterior a la página retirada provoca un fallo y recupera su contenido.

- **FIFO** retira la página que lleva más tiempo residente. Un acceso a una página presente no cambia su orden.
- **Clock** recorre las páginas usando el bit `Accessed` de sus entradas de tabla. Cuando encuentra ese bit activo, lo limpia, invalida la traducción y da una segunda oportunidad. Retira la primera página que encuentra con el bit desactivado. No implementa LRU exacto.

Para observar cada algoritmo:

```text
fifodemo 6 3
clockdemo 6 3
```

Cada comando devuelve su propio PID. Después de unos segundos, ambos deben informar que verificaron los datos. Con seis páginas y tres marcos, cada demostración produce 12 fallos, 9 reemplazos y 6 recuperaciones. Usa `vmstat PID` para inspeccionar cada proceso y `kill PID` para terminarlo.

Los argumentos deben cumplir `1 <= marcos <= paginas <= 64`. El límite de marcos corresponde únicamente a las páginas de esa región; no incluye directorios, tablas ni la página de datos inicial del proceso. Cada región elige sus propias víctimas. Si faltan marcos físicos, puede reutilizar una víctima de la misma región incluso antes de alcanzar su límite.

**El respaldo es RAM preasignada, no swap en disco.** Hay 64 espacios de 4 KiB, equivalentes a 256 KiB, compartidos entre todas las regiones FIFO y Clock. Al reservar una región se ocupa un espacio de respaldo por página virtual, aunque todavía no se haya usado. Esto garantiza dónde guardar una víctima, pero no aumenta la RAM disponible. Si no hay suficientes espacios, la reserva se rechaza sin dejar recursos a medio asignar.

### Comparación con la misma secuencia

```text
vmcompare 3
```

El proceso ejecuta dos pasadas, primero FIFO y después Clock. Cada una empieza con una reserva nueva, las mismas cinco páginas y el mismo límite de marcos. Se utiliza esta secuencia de 24 referencias:

```text
0 1 2 3 1 4 1 2 0 3 4 2 0 1 4 3 0 1 2 4 1 0 3 4
```

Cada referencia verifica y actualiza los 4 KiB de la página indicada mediante accesos reales. Los contadores se capturan antes de una comprobación final de todas las páginas, para que esa comprobación adicional no altere la comparación mostrada.

Con tres marcos y recursos disponibles, los resultados de la secuencia son:

| Algoritmo | Fallos atendidos | Reemplazos | Recuperaciones | Inspecciones de víctimas | Segundas oportunidades |
|---|---:|---:|---:|---:|---:|
| FIFO | 21 | 18 | 16 | 18 | 0 |
| Clock | 20 | 17 | 15 | 38 | 21 |

El comando comprueba los datos en ambas pasadas y el proceso termina automáticamente. También se puede cancelar con `kill PID`. Prueba `vmcompare 4`: para esta misma secuencia, FIFO tiene 10 fallos y Clock 12. El resultado depende de la secuencia y del número de marcos; Clock no es siempre el que menos fallos produce. Con cinco marcos, ambos tienen cinco fallos iniciales y ningún reemplazo.

### Estadísticas, protección y límites

`vmstat PID` muestra los contadores de las regiones vigentes del proceso. `meminfo` muestra la ocupación actual y los contadores acumulados desde el arranque. Los fallos, reemplazos y recuperaciones acumulados no vuelven a cero al terminar un proceso. Además, incluyen las comprobaciones finales de las demostraciones, por lo que pueden superar las cifras de la secuencia mostradas por `vmcompare`.

Cuando terminan todos los procesos de prueba, las páginas reservadas y residentes deben quedar en cero, el respaldo ocupado debe quedar en `0/64` y los marcos libres deben regresar al valor inicial, siempre que no queden otras asignaciones activas. Las tablas vacías conservadas para facilitar recargas también se liberan al destruir la región o el espacio de direcciones.

`faultdemo` crea un proceso que intenta escribir en una dirección sin mapear. El manejador registra el fallo y termina ese proceso; la shell sigue funcionando. Un fallo de página en el proceso del sistema detiene el kernel.

La API permite reservar regiones de solo lectura y la protección de escritura está activada mediante `CR0.WP`. Los accesos fuera de una reserva, las violaciones de permisos y los fallos que no pueden resolverse por falta de recursos terminan el proceso de trabajo. Si hace falta una tabla nueva y no hay un marco para ella, el respaldo por sí solo no permite resolver el fallo.

Aunque los procesos tienen mapeos propios, todos se ejecutan en **ring 0** y comparten las regiones del kernel. Esto no proporciona protección completa entre procesos ni separación entre modo usuario y núcleo. La memoria bajo demanda y el reemplazo se limitan a las regiones reservadas para esas funciones; no se aplican a las pilas ni al código del kernel.

## Deadlocks

La detección sigue las dependencias entre hilos: qué mutex espera cada uno y qué hilo lo posee. Si esa cadena forma un ciclo, hay una espera circular.

Para reproducirla:

```text
deadlock demo
deadlock check
threads
deadlock resolve
deadlock check
```

La demostración crea dos hilos que toman dos mutex en orden inverso. Necesita algunas conmutaciones del planificador; si consultas demasiado pronto, repite `deadlock check` después de unos instantes.

`deadlock resolve` cancela una de las esperas. El hilo afectado puede reanudarse, liberar el mutex que tenía y permitir que el otro continúe. Si revisas el grafo inmediatamente después, puede hacer falta otra conmutación para ver la recuperación completada.

Fuera de esta demostración, `mutex_lock` rechaza una solicitud que formaría un ciclo y devuelve `false`. El código que hizo la solicitud debe manejar ese resultado y liberar los recursos que ya posee. La detección se limita a dependencias entre mutex de un solo propietario; no es un detector general de bloqueos entre todos los recursos del sistema.

## Pruebas

Las pruebas incluidas se ejecutan en el equipo anfitrión, sin abrir QEMU:

```bash
make test
```

Comprueban las operaciones básicas de archivos y directorios, las rutas inválidas, los límites y el reinicio del VFS. Este comando no ejecuta pruebas del planificador, de la paginación ni de los montajes anidados.

### Validación integrada en QEMU

Para comprobar el kernel, ejecuta `make run` y usa los ejemplos anteriores con varios procesos activos a la vez:

1. Anota los marcos libres de `meminfo`. Crea dos procesos con `spawn` y agrega dos hilos a uno de ellos con `thread PID nombre`.
2. Revisa `ps`, `threads` y `procmap PID`: los contadores deben avanzar y las páginas privadas de procesos distintos deben usar marcos diferentes.
3. Ejecuta `demanddemo` y `clockdemo 6 3`. Espera la verificación de datos y comprueba las cifras con `vmstat PID`.
4. Ejecuta `vmcompare 3` y espera los resultados antes de continuar.
5. Crea y lee un archivo, monta RAMFS sobre su directorio y desmonta la instancia. El archivo original debe reaparecer con su contenido.
6. Ejecuta `deadlock demo`, espera a que se forme el ciclo, consulta `deadlock check` y recupera el sistema con `deadlock resolve`. Los demás procesos deben continuar.
7. Ejecuta `faultdemo` y confirma que solo termine ese proceso. Consulta `ioinfo`: con `make run`, la entrada de terminal llega por COM1 y PS/2 puede permanecer en cero.
8. Termina con `kill` los procesos que siguen activos y libera cualquier página creada con `pagealloc`. Compara `meminfo` con el estado inicial. El shell e `idle` deben ser los únicos hilos activos, aunque queden registros `TERMINATED`.

Durante el desarrollo se verificaron el kernel con 16 MiB de RAM y el arranque mediante ISO con 64 MiB. También se comprobaron la conservación de datos, las regiones de solo lectura, la falta de memoria, la liberación de recursos y la comparación de FIFO y Clock con uno a cinco marcos. La validación integrada sobre la 0.13.0 recuperó todos los marcos y dejó vacíos los espacios de respaldo. Estas comprobaciones del kernel son distintas de las pruebas VFS que ejecuta `make test`.

## Organización del código

| Ruta | Contenido |
|---|---|
| `boot/` | Arranque Assembly, script del enlazador y configuración de GRUB. |
| `kernel/` | Inicialización, consola, memoria, procesos, sincronización y deadlocks. |
| `kernel/interrupts/` | Excepciones, interrupciones y rutinas de entrada Assembly. |
| `kernel/fs/vfs.c` | Resolución de rutas, nodos y tabla de montajes. |
| `kernel/fs/ramfs.c` | Directorios y archivos almacenados en RAM. |
| `kernel/shell/` | Lectura de comandos, análisis de argumentos y ejecución. |
| `drivers/` | VGA con historial, puerto serie, teclado, ratón PS/2 y temporizador. |
| `include/alpacos/` | Interfaces y constantes del kernel. |
| `lib/` | Funciones de cadenas y memoria usadas por el kernel. |
| `tests/` | Pruebas del sistema de archivos en el anfitrión. |

Los archivos generados al compilar quedan en `build/`.

## Alcance de esta versión

AlpacOS es un sistema educativo para una CPU. `spawn` ejecuta una rutina de demostración compilada dentro del kernel; no carga programas externos. La GDT usa segmentación plana. No hay modo usuario, ejecución multiprocesador ni un cargador de aplicaciones.

RAMFS es el único sistema de archivos incluido. El VFS resuelve las rutas y delega las operaciones en la instancia montada correspondiente. El acceso se realiza por rutas y sobre archivos de texto completos: no hay descriptores por proceso, permisos, usuarios ni almacenamiento persistente en disco. Los datos se pierden al desmontar la instancia o al reiniciar.

La paginación bajo demanda, FIFO y Clock funcionan sobre páginas anónimas reservadas. El respaldo usa RAM del kernel y no hay swap en disco. La detección de deadlocks se limita al grafo de mutex de un solo propietario; no cubre cualquier combinación de recursos ni sustituye la comprobación de errores en el código que usa la sincronización.
