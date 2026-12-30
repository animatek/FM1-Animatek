# Los firmwares que hay, cuáles triunfan y cómo están hechos

Datos del 2026-11-06. El emulador corre **154 firmwares** (lista completa con enlaces en
`terceros/fm1-emu/README.md`); en solo cinco semanas desde el primero (26/09).

## Los que más triunfan (estrellas en GitHub, 06/11)

| ★ | Firmware | Autor | Qué es | Licencia |
| ---: | --- | --- | --- | --- |
| 744 | **SLOOP** | isod89 (3dSam) | groovebox en directo de 4 pistas | GPL-3.0 |
| 654 | **Felucca** | Hügelton (Leo Kuroshita) | el original: 14 motores, secuenciador, editor web | GPL-3.0 |
| 312 | FM1 Open | M-VAVE | el oficial abierto (motor cerrado) | GPLv3 + excepción |
| 221 | **X0X** | Charles Vestal | groovebox: 909, 808 y dos 303 | GPL-3.0 |
| 214 | JIANT | juanjiant-bit | groovebox «biosintética», FM6 con Dexed | GPL-3.0 |
| 187 | Melodee | keremimo | sinte con editor web | GPL-3.0 |
| 136 | Skiff | illuminus5 | groovebox de 6 pistas, 14 motores | GPL-3.0 |
| 114 | **AMB-1** | Charles Vestal | ambient generativo, Music for Airports | MPL-2.0 |
| 102 | ChoralRoot | Quixotic7 | máquina de acordes | GPL-3.0 |
| 83 | GHOULBOX | jasonpersinger | dungeon synth (fork de Felucca) | GPL-3.0 |
| 77 | FoMni | Charles Vestal | arpa de acordes estilo Omnichord | GPL-3.0 |
| 76 | Clipper | isod89 | sinte profundo: 23 motores, 407 sonidos | GPL-3.0 |
| 65 | LOOM-8 | Charles Vestal | groovebox estilo OP-XY | MPL-2.0 |

**Lo que se lleva:** las **grooveboxes** (SLOOP, X0X, JIANT, Skiff, LOOM-8) y los
**generativos que suenan solos** (AMB-1, y detrás Bunker Evolved, DUB-1, HYP-1, Tessera,
Berlinan, Jam Playground). Luego, las **imitaciones de clásicos** (Juno, Minimoog, CS-80,
Rhodes, Omnichord, HiChord, OP-XY, J-6). Charles Vestal es el autor con más éxitos: hace
máquinas con una idea clara y un manual cuidado.

**Lo que ya existe y nos toca de cerca** (para no repetir y para aprender):

- **Kitten Rack** (Black Kitten Devices, GPL-3.0): **un modular dentro del FM-1**. Más de 50
  módulos estilo Eurorack (VCO, ladder, low pass gate, Turing, Marbles, Euclidean, Lorenz,
  Maths, eco de cinta, muelle, granular) con cables, editados en el propio FM-1 o en un editor
  web; 33 patches de fábrica. Es exactamente la base para la idea de leer `.pch` del G1.
- **BB1** y **X0X**: un bajo **303 derivado de Open303** (Robin Schmidt, MIT), con
  sobremuestreo, en `terceros/bb1-firmware/firmware/src/bb/x0x/bass303.c`. Prueba que un
  303 serio cabe y va en tiempo real.
- **GATOR**: **Plaits de Mutable entero**, sus 24 modelos. **Bubba Machine** usa los 808 y 909 de Plaits.
- **April OS** (sampler estilo Casio SK-1), **CHOPPAH** y **Amenity** (breaks), **Bytemania** (bytebeat).

## Novedades de noviembre: guion del vídeo de firmwares

Datos del 2026-11-25, sacados de los repos y de la prensa (ver Fuentes). **Ninguno probado
todavía en el FM-1 ni en el emulador.** Firmware oficial nuevo no hay: el último sigue siendo la
**V16** (21/10, multitímbrica). La prensa ya habla de «decenas» de firmwares (MusicRadar) y
les.audio dice que sigue **251**: eran 154 el 06/11.

### Los clásicos que llegan al FM-1

| Firmware | Autor | Qué emula | Base | Licencia | Estado (25/11) |
| --- | --- | --- | --- | --- | --- |
| **D-FIDDY** | lewhomusic | Roland **D-50** (síntesis LA) | fm1-base | GPL-3.0 | repo del 22/11, 3 ★, **sin binarios** |
| **InfeKt-FM1** | j0kerpack (Alemania) | Access **Virus B/C** (VA) | fm1-base y felucca-bsp | GPL-3.0 | 1.19.8 **beta**, repo del 18/11, 23 ★ |
| **Guru-600** | Marc Massé (MarcGoudy) | Sequential **Prophet-600** | Felucca | GPL-3.0 | 1.4.0 (24/11), repo del 25/10, 10 ★ |
| **MONO2K** | Iñigo Hernández | Elektron **Monomachine** (groovebox) | Felucca (su cargador) | GPL-3.0 | 1.13 (20/11), repo del 16/10, 36 ★ |

**D-FIDDY.** El motor LA de PicoFaceD5 (de la PicoVintageSynthCollection), que según el autor
da las mismas muestras que el original, a los 32 kHz del D-50. Trae 2 tonos con 4 parciales,
chorus y reverb, dos bancos de 64 patches, ARP, un secuenciador de 64 pasos y una página XY que
hace de joystick. Habla la SysEx del D-50, así que valen los editores y librerías del D-50. El
README da la CPU por patch: la más pesada, el 79 % con 8 notas.

**InfeKt-FM1.** Un VA de hasta 16 voces, bitímbrico en capas o split, con 3 osciladores por
voz (sync, FM, sub, ruido y ring), 2 filtros multimodo con cuatro rutas, 3 LFO, una matriz de
modulación de 6 ranuras, efectos (con un shimmer de Particles), arpegiador, secuenciador y 11
sonidos de batería. **Carga patches del Virus**; ninguna fuente habla de SysEx. Tiene editor
web y se instala desde Chrome o Edge.
- **Hecho con IA:** según el autor y Synth Anatomy, la primera versión salió de un «bucle de
  agentes» con dos equipos de agentes y luego la pulió a mano. Dice que no lleva código del Virus.
- Es una beta «probada en pocos aparatos», según su propia web.

**Guru-600.** El Prophet-600 de 1982 sobre Felucca, que mantiene sus otros 13 motores y su
secuenciador: 2 osciladores con sync, filtro de 24 dB, Poly-Mod y 6 voces (8 opcionales).
Trae 255 sonidos, entre ellos los 100 de fábrica con sus nombres. Tiene MORPH y MUTATE, carga
y guarda `.syx` del P600 y sigue el mapa MIDI del firmware de GliGli. Lleva editor web, apps de
Mac y Windows y documentación en 7 idiomas.
- **Enlace con ATEK303:** trae **lector de pantalla para ciegos**, como el nuestro desde la 1.4.
  Ya somos dos firmwares del FM-1 que lo llevan.

**MONO2K.** Seis máquinas mono, un secuenciador de 64 pasos con *parameter locks*, *trig
conditions* y *ratchets*, un bus lofi y una pantalla de 1 bit con glitches «estilo PS1». Desde
la 1.11 hace acordes en una pista (POLY). Se puede probar en el navegador (el mismo núcleo en
WebAssembly) y **también corre en el Ableton Move** (versión aparte, 0.9). Hay un Max for Live
hecho a partir de su código, de otro autor. Se instala desde The Firmware Hub o desde su
instalador.
- **Para el vídeo:** el autor es español.
- Guarda sus datos en los últimos 128 KB del área de datos: **su primer guardado pisa lo que
  dejó otro firmware ahí**. Antes de cambiar, copia de seguridad con el firmware que haya.

### Ojo: el chip nuevo de las unidades de otoño

Las FM-1 vendidas desde otoño de 2026 (las que llevan el **logo de M-VAVE delante**) traen otro
chip de flash, el **UC25HQ80** (`0xB36014`). Las primeras llevaban un Puya (`0x856014`). Un
firmware que no lo reconoce no puede guardar ni actualizarse, y de ahí vienen la mayoría de los
«brickeos» de los foros. M-VAVE no ha dicho nada oficial.

- **Qué firmwares lo soportan** (según cada uno): Felucca desde la 1.8.2; MONO2K desde la 1.9.2
  (con la 1.9.1 o anteriores hay que pasar una vez por el modo de descarga del chip); InfeKt-FM1
  en las dos revisiones, aunque en las nuevas no instala el m-bootloader. **Guru-600 y D-FIDDY
  no lo dicen** en sus README.
- **Cómo saber qué chip tienes:** algunos firmwares lo enseñan al arrancar o en un menú
  (InfeKt, en GLO > ABOUT: `FLASH B36014`; MONO2K, `FLASH ??` si no conoce el chip).
- **Casi nunca es un brick de verdad.** Según el FM1 Unbricker, suele pasar al ir y volver entre
  la V15 y la V16, o al salir de un firmware de la comunidad, y se arregla con su página. Queda un
  caso sin explicar en el hub de aroum: sin pantalla, sin USB y solo el LED rojo de carga.
- **Regla para el vídeo:** antes de flashear, mirar en el «qué hay de nuevo» de cada firmware si
  soporta el chip nuevo, y hacer copia de la flash (`docs/03-rescate.md`).

## AMB-1 por dentro

`terceros/fm1-amb` (MPL-2.0). El motor entero son **1.784 líneas en un solo archivo**,
`app/dsp/amb.c`, más 1.474 de pantalla (`ui.c`). Está hecho sobre **fm1-base**.

**La idea:** no se toca, se cuida. Cuatro capas tiran de **una misma escala** (la tónica y
hasta 11 notas más; cada tecla mete o quita una nota) y de **un acorde que va derivando**:

| Capa | Cómo suena | Cómo se genera |
| --- | --- | --- |
| **PAD** | cuatro voces que «respiran»: Rhodes por FM o voces (sierras por dos formantes), filtro suave y chorus | cada voz crece, se sostiene y se apaga con su propio ciclo, de duraciones desiguales (1; 1,21; 1,43; 1,67), como los loops de *Music for Airports*. Al cambiar de acorde (cada 20 s a 5 min), las voces con notas comunes se quedan y las otras entran de nuevo, con conducción de voces mínima |
| **BELLS** | campanas suaves de **FM de dos operadores** | **cuatro loops de cinta de 13, 17, 23 y 29 negras** (números primos: nunca coinciden igual). Cada uno lleva una frase corta que se desplaza contra las otras. EVOLVE cambia una nota de vez en cuando; DENSITY, cuántas notas lleva cada loop |
| **BASS** | un seno y su suboctava, con glide | la tónica del acorde, a veces la quinta |
| **PULSE** | un golpe suave, un hat cerrado y uno abierto | tres patrones **euclidianos** de 16, 12 y 7 semicorcheas: polirritmia. HITS dice cuántos golpes; los patrones giran y cambian |

Por encima, **el ARC**: una marea lenta de minutos entre escaso (menos campanas, vocal más
oscura, menos pulso, más reverb) y lleno. Y **silencios**: el pulso se calla unos compases, el
bajo un acorde, un loop una pasada. Después, la cadena de *Discreet Music*: un Echoplex (160 ms
con realimentación), un loop de cinta de ~5,6 s con dos cabezas (cada repetición más oscura) y
la **reverb de placa de Dattorro**. FREEZE congela el acorde y deja la placa sonando para siempre.

**Lo técnico que vale copiar:**
- `en_render()` va en la interrupción de audio; todo lo demás manda **comandos a una cola** que
  el render vacía al empezar cada bloque. Así la pantalla nunca corta el audio.
- Todo en `float`, **sin libm**: sus propias funciones rápidas (`fastmath.h`).
- Azar con **xorshift** de Marsaglia; ritmos con **Bjorklund** (Toussaint).
- Ocho «piezas» = recetas de todos los parámetros (`en_piece`).
- Sigue el **reloj MIDI** si le llega, y manda MIDI por USB.

Para leer: `app/dsp/amb.h` (la explicación entera en el comentario de arriba) y luego `amb.c`.

## Cómo metieron a Mutable Instruments

Emilie Gillet publicó el código de sus módulos con **licencia MIT** (el de los módulos; el
hardware es CC-BY-SA), así que se puede portar con su aviso de copyright. Hay dos maneras:

1. **Portar a coma fija y recortar** (Felucca, motor PHYS): los modelos de cuerda y modales
   vienen de **DaisySP** (que a su vez viene de Rings) y las **cuerdas simpáticas de Rings**,
   reescritas en C con enteros (`firmware/src/phys_symp.c`, `phys_dsp.c`). Recortan donde el
   chip no llega: **3 cuerdas simpáticas en vez de 7**, líneas de retardo de 256 muestras a
   16 bits, filtros más simples. Cada archivo explica en su cabecera qué cambió («Departures»).
   Tienen tests que comparan el resultado con el original en coma flotante.
2. **Portar entero** (GATOR con Plaits): el modelo completo, porque Plaits es monofónico y cabe.

El patrón: elegir el módulo, portar lo justo, medir CPU con los tests (Felucca guarda el coste
de cada motor en `tests/cpu_baseline.txt`) y escribir qué se ha simplificado.

## Fuentes

- La lista: <https://github.com/joakimeriksson/fm1-emu> y <https://thefirmwarehub.com>
- Lista curada: <https://github.com/cicloid/awesome-fm-1>
- AMB-1: <https://github.com/charlesvestal/fm1-amb> · Kitten Rack: <https://github.com/BlackKittenDevices/kitten-rack>
- Felucca (créditos de Mutable en `CREDITS.md` y `LICENSING.md`): <https://github.com/hugelton/Felucca>
- Noviembre: D-FIDDY <https://github.com/lewhomusic/d-fiddy> · InfeKt-FM1
  <https://j0kerpack.github.io/InfeKt-FM1/> y <https://github.com/j0kerpack/InfeKt-FM1> · Guru-600
  <https://github.com/MarcGoudy/guru-600> · MONO2K <https://github.com/InigoHernandez/mono2k>
- Prensa: Synth Anatomy (InfeKt, 21/11)
  <https://synthanatomy.com/2026/11/j0kerpack-infekt-fm1-acess-virus-inspired-va-synth-firmware-for-the-m-vave-fm-1.html> ·
  Synthtopia (InfeKt, 21/11; MONO2K, 23/11) <https://www.synthtopia.com/content/2026/11/23/free-firmware-turns-m-vave-fm-1-into-an-elektron-monomachine-inspired-groovebox/> ·
  MATRIXSYNTH (Guru-600, 10/11) <https://www.matrixsynth.com/2026/11/guru-600-10-free-prophet-600-firmware.html> ·
  MusicRadar (Shrub, 16/11) · les.audio <https://les.audio/guides/m-vave-fm-1>
- El chip nuevo: Piano & Synth <https://pianoandsynth.com/m-vave-fm-1-custom-firmware-collection/> ·
  <https://github.com/aroum/fm1-custom-fw> · FM1 Unbricker <https://quixotic7.github.io/MvaveFM1Unbricker/>
- Firmware oficial V16: <https://fwradar.com/p/m-vave-fm-1>
