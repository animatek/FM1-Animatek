# Editor web del ATEK303: propuesta (30/11/2026)

Sin empezar. Primero lo que hacen los editores que ya existen, luego cómo sería el nuestro: pantallas, mensajes
SysEx y fases.

## Lo que hacen los otros

**SHRUB** (Xfer, cerrado; visto en el vídeo del 15/11, <https://shrub.audio/editor/>)
- Todo el sinte en una pantalla grande, con el aspecto de Serum 1, y pestañas: OSC, FX, MATRIX, GLOBAL, SEQ, LIBRARY.
- **Funciona sin el FM-1**: el mismo motor suena en el navegador. Con *Connect FM-1* va en los dos sentidos: giras en
  la web y se mueve en el aparato, y al revés. *Browser sound* se quita para oír solo el FM-1.
- *Get from FM-1* trae los 128 slots; *Send to FM-1* escribe solo lo que ha cambiado.
- Teclado en pantalla (y el del ordenador, Z/X la octava), importa presets de Serum 1 y exporta a Serum 2.
- Es lo que más gustó en el vídeo: «con el editor tienes el sinte entero delante, en grande».

**Felucca** (GPL-3.0, `terceros/Felucca/web/`) y **Melodee** (su derivado, mismo editor ampliado)
- Un solo `editor.html` (5.000 líneas, en varios idiomas) con pestañas: Sound, FM6, Sequencer, Tracks, Library,
  Samples, Projects, Settings.
- **Protocolo SysEx documentado** (`EDITOR_PROTOCOL.md`, `F0 7D 46 4C <cmd> … F7`), y lo mejor que tiene:
  - `INFO` dice la versión y lo que sabe hacer (bloques de capacidades), así el editor sirve para varias versiones.
  - `DESC` hace que **el propio firmware describa cada parámetro** (nombre, rango, unidad, nombres de un enum): el
    editor se adapta solo cuando el firmware añade parámetros.
  - `GET` / `SET` / `DUMP`, y `WATCH` + `PING`: mientras el editor mira, el aparato le empuja los cambios
    (`CHANGED`, agrupados cada 20 ms; `RELOAD` al cargar un preset). Si no hay `PING` en 3 s, deja de empujar.
  - **Una petición cada vez**: el aparato guarda una trama SysEx hasta contestarla; la segunda se pierde.
  - Presets de usuario (`UP_LIST`, `UP_GET`, `UP_PUT`…) y copia completa (`BACKUP_*`, datos en pack7).
- Biblioteca local y ficheros `.json` (un sonido, una librería, un banco) con los valores **por nombre**, no por
  número, para que un fichero viejo cargue en un firmware nuevo.
- Melodee añade importar `.syx` de otros sintes (DX7, CZ-1, Prophet).

**JIANT FM** (Juan Jiant, GPL-3.0, <https://juanjiant-bit.github.io/JIANT/>; leído el 30/11)
- También deriva de Felucca: el mismo protocolo (`F0 7D 46 4C`) y el mismo editor, con dos pestañas más: **ROLL**
  (un piano roll) y **MATH** (su motor de bytebeat: BYTE, FLOAT, 4BIT, 8BIT, 1BIT). El secuenciador tiene carriles de
  velocidad, probabilidad y ratchet, y un generador **EUCLID** (golpes, pasos, rotación).
- Lo que más destaca no es el editor, sino **JIANT Studio**: una sola página con todo. Instalar (con copia antes), el
  editor, **la pantalla del FM-1 en grande** (también en el móvil), el emulador tocable con MIDI, **grabar a WAV y
  MIDI** (mezcla o pistas sueltas), proyectos y copias, «cómo funciona» con cada motor animado, y el rescate de un FM-1
  bloqueado. En seis idiomas.
- En su HOME cada pista es una criatura dibujada por el firmware, que crece con su audio: la misma idea que nuestro
  viaje en bici.

**Qué copiamos:** de SHRUB, la pantalla grande con todo a la vista, los dos sentidos y que funcione sin el FM-1; de
Felucca, el protocolo (`INFO`, `DESC`, `WATCH`, una petición cada vez) y los ficheros por nombre; de JIANT, juntarlo
todo en una página (instalar, editar, copia, la versión de navegador) y, más adelante, grabar y ver la pantalla en
grande.

## Lo que ya tenemos

- Instalador y copia de presets en la web (`gh-pages`, WebMIDI en Chrome/Edge), con la barra del sitio.
- La copia por USB de fm1-base (`AT64`): los 32 presets y las opciones, ya probada.
- `APP_SYSEX` en fm1-base: tramas de hasta 640 bytes que el firmware recibe en su bucle.
- La versión de navegador (`play/`): el ATEK303 entero en WebAssembly.
- MIDI de salida: notas del secuenciador, reloj y (desde el 30/11, con OPTIONS > KNOB CC OUT) K1–K4 como CC 74–77.

## Pantallas

Una página, con una barra fija arriba y cuatro pestañas. Letra grande y todo a la vista, sin menús escondidos.

**Barra:** CONNECT FM-1 (estado: conectado, versión), SONIDO EN EL NAVEGADOR (sí/no), GET FROM FM-1, SEND TO FM-1,
ARCHIVO (abrir y guardar sonido o banco), y PLAY/STOP con el tempo.

1. **SONIDO**: las 8 páginas del aparato en una pantalla.
   - La voz como un panel de 303: CUTOFF, RESO, ENV MOD, DECAY, ACCENT, TUNE, GATE y WAVE (la lista de 14 con sus
     nombres), con la curva del filtro dibujada.
   - Debajo, la fila de efectos: DELAY (time, feedback, tone, mix), CHORUS (type, rate, depth, mix), DRIVE (type,
     drive, tone, level), REVERB (decay, damp, pre-delay, mix).
   - Los mismos diales que en la pantalla del FM-1 (ámbar y azul) y los mismos nombres.
2. **PATRÓN**: lo que más gana con pantalla grande.
   - El generador: DENSITY, RANGE, ACCENTS, SLIDES, la semilla y GENERATE / MUTATE / UNDO.
   - El secuenciador: STEPS (1–64), SCALE, ROOT, TEMPO, octava.
   - **Los 64 pasos** en cuatro filas de 16, como un piano roll: nota, octava, y carriles de GATE, ACC, SLIDE y TIE;
     el paso que suena, encendido. Clic para poner o quitar, arrastrar para cambiar la nota.
3. **PRESETS**
   - Los 32 del FM-1 con su nombre: cargar, guardar el sonido actual encima, renombrar, borrar, mover.
   - Una biblioteca en el navegador (guardada en el propio navegador) para tener más de 32 y pasarlos al FM-1.
   - Ficheros: `.atek` (un preset) y `.atekbank` (los 32), en JSON con los valores por nombre, para compartirlos.
4. **OPCIONES**: color, canales MIDI, notas y reloj de salida, CLK OFFSET, el ajuste fino del 303 (pulso, droop,
   drive, slide, deriva…), la copia y restauración completas (lo que ya hace la página `backup/`) y la versión del
   firmware con el enlace al instalador.

Abajo, siempre: un teclado de dos octavas (también con el del ordenador) y OCT −/+.

## Mensajes SysEx

Trama: `F0 7D 41 54 <cmd> <datos…> F7` («AT»). `7D` es el ID no comercial, como Felucca; fm1-base ya usa
`F0 7D 4C …` y el lector de pantalla `F0 7D 53 52`, así que `41 54` está libre. Una petición, una respuesta con el
mismo `cmd`; el editor manda una cada vez y espera.

Valores: `v14`, dos bytes de 7 bits (LSB primero), 0..16383. Un parámetro continuo va de 0 a 16383; uno de lista o
entero, su número (WAVE 0..13, STEPS 1..64, TEMPO 30..300).

| cmd | nombre | pide | responde |
| --- | --- | --- | --- |
| 1 | INFO | — | versión (texto), versión del protocolo, nº de parámetros, nº de opciones, pasos (64), presets (32) |
| 2 | DESC | ámbito, id | tipo (continuo, lista, entero), mín, máx, por defecto, nombre, unidad, y los nombres de la lista |
| 3 | GET | ámbito, id | ámbito, id, v14 |
| 4 | SET | ámbito, id, v14 | ámbito, id, v14 (ya recortado al rango) |
| 5 | DUMP | — | preset cargado, si hay cambios sin guardar, y todos los parámetros (ámbito 0) |
| 6 | WATCH | 0/1 | 0/1. Mientras está a 1, el aparato empuja 8, 9 y 13; se apaga solo a los 3 s sin peticiones |
| 7 | PING | — | 0 (cada segundo, para seguir mirando) |
| 8 | CHANGED (empuje) | — | ámbito, id, v14: algo cambió en el aparato (un mando, una página), cada 20 ms como mucho |
| 9 | RELOAD (empuje) | — | preset: se cargó un preset o se generó un patrón nuevo; el editor vuelve a pedir `DUMP` y el patrón |
| 10 | PATTERN_GET | — | longitud, semilla, y los 64 pasos (puerta, nota, octava, acento, slide, tie) en pack7 |
| 11 | PATTERN_SET | longitud, los 64 pasos | 0 / error |
| 12 | STEP_SET | paso, puerta, nota, octava, acento, slide, tie | el paso tal como queda |
| 13 | STEP (empuje) | — | el paso que suena (para encender la columna), como mucho uno cada 50 ms |
| 14 | GEN | 0 generar, 1 mutar, 2 deshacer | 0 / sin cambios; luego `RELOAD` |
| 15 | TRANSPORT | 0 stop, 1 play, 2 consulta | sonando 0/1, tempo |
| 20 | PRESET_LIST | — | 32 × (usado, nombre) |
| 21 | PRESET_GET | hueco | el registro del preset (nombre, parámetros, patrón), en pack7 |
| 22 | PRESET_PUT | hueco, registro | 0 / error (escribe en la flash: hasta 1 s) |
| 23 | PRESET_LOAD | hueco | 0 / vacío (sonando: al final del patrón, como en el aparato) |
| 24 | PRESET_SAVE | hueco, nombre | 0 / error: guarda el sonido actual |
| 25 | PRESET_ERASE | hueco | 0 / error |

Ámbitos: 0 = parámetros del sonido y del patrón; 1 = OPCIONES. Ids del ámbito 0, en el orden de las páginas: la voz
(TUNE, CUTOFF, RESO, ENV MOD, DECAY, ACCENT, WAVE), el generador (DENSITY, RANGE, ACCENTS, SLIDES, GATE), el
secuenciador (STEPS, SCALE, TEMPO, ROOT) y los 16 de efectos. Los nombres los da siempre `DESC`, como en Felucca.

La copia completa no lleva comandos nuevos: es la de fm1-base, que ya funciona.

## Sin coste cuando no se usa

El editor no tiene interruptor: está dormido mientras no hay nadie conectado. El firmware solo mira una trama SysEx
cuando llega, y sin editor no llega ninguna (coste: cero). Al conectar, el editor manda `WATCH 1` y el aparato empieza
a avisarle de los cambios; si deja de recibir `PING` 3 s (pestaña cerrada, cable fuera), vuelve a dormirse solo.

## Fases

1. **Firmware:** los comandos 1–9 y 20–25 (parámetros, empujes y presets), con pruebas en el simulador. Un script
   en Python que los use antes de que exista la web.
2. **Web, primera versión:** CONNECT, pestañas SONIDO y PRESETS, ficheros `.atek` y `.atekbank`. En `gh-pages`,
   junto al instalador.
3. **Patrón:** comandos 10–15 y la pestaña PATRÓN con los 64 pasos.
4. **Sin FM-1:** que la web suene sola con la versión de navegador que ya tenemos, como SHRUB.

## Decidido

- **30/11: el mapa de CC de entrada es el de salida:** 74 cutoff, 75 reso, 76 env mod, 77 decay, 78 accent, 79 tune,
  80 wave. K1–K4 mandan 74–77 solo con OPTIONS > KNOB CC OUT encendido (apagado de serie), con el valor del parámetro
  que mueve el mando en la página donde esté.
- **No hay MIDI por el TRS de salida:** el minijack del FM-1 es solo de entrada (fm1-base, `plat.h`). Todo el MIDI sale
  por USB (y podría salir por Bluetooth, ver abajo).

## Cosas a decidir

- **Qué manda cada mando en las otras páginas.** Ahora cada mando manda su CC fijo con el valor del parámetro que
  mueve en esa página: en VOICE, K1 (ACCENT) también sale por el CC 74. Si se quiere que el CC 74 sea siempre el
  cutoff, los mandos solo deberían mandar en la página VCF.
- Si el editor va en inglés (como la web y la cheat sheet) o en los dos idiomas.
- **MIDI hacia un sinte sin ordenador:** por Bluetooth MIDI (fm1-base lo trae; hace falta un receptor BLE para el
  sinte y cuesta memoria) o con el FM-1 como anfitrión USB de un cable USB-MIDI (fm1-base también lo trae; mientras
  tanto no hay ordenador). Sin probar ninguna de las dos.
