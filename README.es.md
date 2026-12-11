# Gabare — el tracker de KAWA, los motores de Skiff y de JIANT

![Gabare: la pantalla de arranque](docs/img/gabare/boot.png)

**[Instalar Gabare](https://jpa67.github.io/Gabare/)** · [Enviar un banco DX7](dx7.html) · [El manual](manual/es.html)

[Français](README.fr.md) (la descripción completa de lo que añade Gabare) · [English](README.md) · **Español**

Gabare es un firmware libre para el **M-VAVE FM-1**: es [KAWA](https://github.com/Guizmoh/Kawa-Tracker-Fm1) de
Omnipotard (el tracker, sus seis pistas, sus efectos, sus herramientas, su instalador) con diecisiete motores de
síntesis más, tomados de otros cinco firmwares del FM-1 (Skiff, JIANT, SLOOP, Clipper, Guru-600), un arpegiador en el
teclado y bancos DX7 en la pista FM. Todo lo que el manual dice del tracker de KAWA vale para Gabare. Esta página es un
resumen; el detalle está en [README.fr.md](README.fr.md) (en francés) y [README.md](README.md) (en inglés).

> **Estado: 0.15, beta.** Las versiones 0.1 a 0.8 se probaron en un FM-1 real, y la 0.10 (los dos núcleos) también.
> Instalar un firmware no oficial es bajo tu responsabilidad, pero siempre puedes
> [volver al firmware oficial](#volver-al-firmware-oficial).

| | | |
| --- | --- | --- |
| ![ANALOG](docs/img/gabare/son-analog.png) | ![PHYS](docs/img/gabare/son-phys.png) | ![STRING](docs/img/gabare/son-corde.png) |
| ![El arpegiador](docs/img/gabare/arpege.png) | ![Una voz DX7 en la pista FM](docs/img/gabare/fm-dx7.png) | ![El arranque](docs/img/gabare/boot.png) |

## Lo que Gabare añade a KAWA

- **Veintiún motores:** PULSE, WAVE, FM y KIT (KAWA); ANALOG, PHASE, LOFI, VOICE, TRIO, WHEEL y PHYS (Skiff); STRING y
  ADD (JIANT); NOISE y FM4 (SLOOP); ACID, JUNO, ENSEMBLE, VPS y MACRO (Clipper); P600, un Prophet-600 (Guru-600).
  **578 sonidos de fábrica.** En la página SOUND, PRESETS recorre los sonidos y ARP mantenido + PRESETS cambia de
  motor. FM suena en una pista; PHYS, ACID, JUNO y P600 en cuatro como máximo, juntos.
- **Un arpegiador en el teclado** (SCL: ARPEGGIO y ARPEGGIO 2): 15 modos, swing, probabilidad, notas retenidas; REC lo
  escribe en el patrón.
- **El efecto de celda ACC:** una nota toca un acorde de hasta 4 notas.
- **La pista FM:** los 12 sonidos de KAWA, las **128 voces originales del FM-1** y las 32 voces de un **banco DX7**
  que envías desde [dx7.html](dx7.html). Gabare no lleva ningún sonido de Yamaha: tú traes tus bancos.
- **Escenas:** la pista de un patrón puede tocar la columna de otro patrón, y cada patrón tiene sus pistas silenciadas.
- **MIDI por canales** (canales 1 a 6 en las pistas 1 a 6, por USB o por la toma MIDI IN), los efectos INSERT de
  SLOOP, y el **MODO PC**: el FM-1 como teclado de Fm1Studio (mantén HOME 2 s para volver).
- **Los dos núcleos del FM-1**, **8 ranuras de guardado**, la actualización mostrada en pantalla.
- **Sin SAMPLE** desde la 0.9: una canción antigua abre sus pistas SAMPLE en el kit PERCUS.

Los proyectos y ajustes de KAWA se cargan tal cual. Al revés no: una canción guardada por Gabare 0.11 o posterior ya
no se carga en KAWA.

## Empezar

| | |
| --- | --- |
| **1. Instalar** | **[Desde el navegador](https://jpa67.github.io/Gabare/)** (Chrome o Edge: conecta el FM-1, pulsa *Installer Gabare*). O descarga [`gabare-0.15.fwsc`](install/gabare-0.15.fwsc) y usa el [lanzador](#instalar) de tu ordenador. |
| **2. Tocar** | Enciende el FM-1 y pulsa cualquier tecla. **REC**, toca las teclas, **PLAY**. **HOME mantenido** muestra la ayuda de la página en la que estás. |
| **3. Aprender** | **[El manual](manual/es.html)** ([EN](manual/index.html), [FR](manual/fr.html)): tutoriales ilustrados, de una canción vacía a una guardada. O prueba Gabare ahora mismo en el **[emulador web](emulator/index.html)**. |

## Instalar

Necesitas un cable USB **de datos** (no uno solo de carga). Enciende el FM-1, conéctalo, cierra cualquier otro
programa MIDI (un DAW, M-UPGRADE) y elige:

- **Desde el navegador (Chrome, Edge, Opera):** abre el [sitio de Gabare](https://jpa67.github.io/Gabare/) y pulsa
  *Installer Gabare* (la página está en francés).
- **Lanzador** (necesita [Python 3](https://www.python.org/downloads/)): descarga este repositorio (botón verde
  *Code*, *Download ZIP*), descomprímelo y luego **Windows**: doble clic en `INSTALL-Windows.bat`; **Mac**: doble clic
  en `INSTALL-Mac.command` (la primera vez: clic derecho, Abrir); **Linux**: `./INSTALL-Linux.sh`. Instalan el paquete
  más reciente de `install/`, ahora [`gabare-0.15.fwsc`](install/gabare-0.15.fwsc).
- **A mano:** `python3 install/fm1_install.py install/gabare-0.15.fwsc` (`--info` dice qué ejecuta el FM-1).

En todos los casos el paquete se comprueba antes de borrar nada, se te pide confirmación y el FM-1 se reinicia en
Gabare. **No lo desconectes mientras escribe:** la pantalla muestra el paso y una barra. Una instalación cortada se
reanuda en el siguiente encendido. El bootloader del chip nunca se escribe. Si Gabare no arranca dos veces seguidas,
el FM-1 abre solo el rescate USB (o mantén **OCT−** al encender): vuelve a lanzar el instalador.

## Volver al firmware oficial

1. Los proyectos de Gabare se pierden: el firmware oficial no sabe leerlos. *Importer le morceau* de Fm1Studio guarda
   una copia de la canción en el ordenador.
2. Usa una alimentación estable y un cable USB de datos. Si Gabare se comporta mal, abre primero el rescate USB (OCT−
   mantenido al encender).
3. Instala el firmware oficial **V15** de M-VAVE con **M-UPGRADE**. Gabare comprueba antes que la herramienta es la de
   M-VAVE y que su paquete corresponde a tu FM-1; si no, no se escribe nada y Gabare sigue funcionando.
4. **No desconectes nada durante la transferencia** (el firmware oficial también reescribe el bootloader). Si se
   detiene, vuelve a conectar y empieza de nuevo.
5. `python3 install/fm1_install.py --info` debe responder `FM-1_015`.

## KAWA

El tracker de Gabare es [KAWA](https://github.com/Guizmoh/Kawa-Tracker-Fm1) de Omnipotard: el secuenciador, sus seis
pistas, sus efectos y herramientas, el instalador, el emulador web y el manual son su trabajo. KAWA es gratuito y
libre; si te gusta, dale las gracias a su autor: **[invita a Omnipotard a una cerveza en Ko-fi](https://ko-fi.com/omnipotard)**.

## Créditos y licencia

Gabare es GPL-3.0-only: puedes usarlo, cambiarlo y compartirlo, y quien recibe un firmware construido a partir de él
recibe también su código fuente. Es [KAWA](https://github.com/Guizmoh/Kawa-Tracker-Fm1) de Omnipotard (con los efectos
en directo de [K-GLITCH](https://github.com/Guizmoh/K-Glitch)), construido sobre
[Dinghy](https://github.com/zvenson/dinghy) (zvenson), [Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita,
Hügelton Instruments) y [SLOOP](https://github.com/isod89/sloop-fm1) (isod89). Sus motores vienen de
[Skiff](https://github.com/illuminus5/skiff) (illuminus5), [JIANT](https://github.com/juanjiant-bit/JIANT) (Juan
Ignacio Antonucci), SLOOP, [Clipper](https://github.com/isod89/clipper-fm1) (3dSam) y
[Guru-600](https://github.com/MarcGoudy/guru-600) (Marc Massé); PHYS tiene modelos de DaisySP y Rings (MIT). El
segundo núcleo viene de felucca-bsp ([Melodee](https://github.com/keremimo/melodee) de Kerem Kilic, Charles Vestal,
Leo Kuroshita; MPL-2.0). El motor FM es msfa (Dexed, Apache-2.0); las voces originales del FM-1 son de M-VAVE
(Apache-2.0). Detalles en [LICENSING.md](LICENSING.md). «M-VAVE» y «FM-1» pertenecen a sus dueños; Gabare no está
hecho ni avalado por ellos, ni por los autores de KAWA, Skiff, JIANT o Guru-600.

*Para desarrolladores:* el código, la compilación, las pruebas y los formatos de archivo están en
[`source/`](source/BUILDING.md).
