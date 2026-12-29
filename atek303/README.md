# ATEK303 para el FM-1

La voz del **ATEK303** de VCV Rack (`../../VCV-Rack/ATEK303`) como firmware del M-VAVE FM-1,
sobre **fm1-base**. Primer paso del plan (ver `../docs/05-ideas-animatek.md`): aprender la
plataforma con un motor que ya es nuestro. Licencia GPL-3.0-or-later, como el ATEK303.

## Estado (2026-12-29): la 1.7.3, publicada

Para el FM-1 y el SMK-37 PRO, en la misma release y con un paquete por aparato. La 1.7.3 añade SEQUENCER ON/OFF y el reloj
del ordenador de paso por el MIDI OUT del SMK-37; la 1.7.2, CONTRAST con cualquier color y SCENE; la 1.7.1, el lector de
pantalla completo en el SMK-37. Javier la ha probado en los dos aparatos. Lo que trajo la 1.7:

- **DENSITY ya no cambia las notas**: bajarla quita pasos, que esperan con su nota, acento y slide; al subirla vuelven los
  mismos. RANGE, ACCENTS y SLIDES cambian solo lo suyo y respetan lo puesto a mano. Prueba `app/tests/density.txt`.
- **OPTIONS > SOUND MODEL**: A CLASSIC (el de siempre) y B CIRCUIT. **SLIDE TIME**: AUTO (120 ms en A, 23 en B), 23, 60,
  120 o 220 ms. El registro pasa a OPT5; los OPT4, OPT3 y OPT2 se pasan solos. Prueba `app/tests/model.txt`.
- **Efectos**: CRUSH en DRIVE, PHASER en CHORUS, delay de hasta 1,2 s y la reverb ROOM de Fune en vez de la placa, con SIZE
  en el sitio de PRE-DELAY. Los presets cargan igual, pero la reverb y el delay no suenan idénticos a la 1.6.1. Prueba
  `app/tests/fx17.txt`.
- **EUCLID** (en EDIT) y la **pantalla en el navegador** por USB (issue #2).
- **LOW CUT**, la novena página: quita graves después de DRIVE y antes de los demás efectos (OFF, 60, 90, 130, 190, 280, 400 y
  600 Hz, 12 dB por octava). Se guarda con el preset, en bits que estaban libres: los de antes lo llevan en OFF, y en OFF el
  sonido sale bit a bit igual. Prueba `app/tests/lowcut.txt`.
- **Dos LFO**: en el FM-1, botón LFO (K1–K4 en vez de F1–F4). En el SMK-37, **ARP** abre el 1 y, otra vez, el 2. F1 DEPTH (a 0, de fábrica, está apagado), F2 WAVE (SINE, TRI, RANDOM suavizada),
  F3 RATE, siempre a tempo (8, 4, 2 y 1 compases, 1/2, 1/4, 1/8 y 1/16), y F4 DEST (CUTOFF, RESO, ENV MOD, DECAY, ACCENT,
  DRIVE, DLY MIX y REV MIX; el 2 empieza en RESO). Arrancan con PLAY y van clavados a los pasos, también con reloj MIDI; suman sobre el mando
  o el step lock, y dos al mismo destino se suman. DEPTH al 100 % es medio recorrido del mando a cada lado. Van con el sonido del preset, en bytes libres del registro: los de antes entran apagados, y apagados el sonido
  sale bit a bit igual. Mutar slides y acentos pasa a **OCT- + ARP** en el SMK-37. En sus páginas la onda va en
  el sitio del ciclista, con el ahora en el centro (a 1/16 se queda quieta y se mueve el punto) y el otro LFO detrás, en
  gris. Pruebas `app/tests/smk37_lfo.txt` y `fm1_lfo.txt`.
- **Bucle de pasos** (solo SMK-37): SEQ mantenido + dos pads repite de uno al otro, en la página de 16 que se ve. Un pad solo lo quita y STEPS se
  queda como estaba; la línea sigue contando por debajo y vuelve donde le toca. No se guarda; otro patrón, o STEPS por debajo de su inicio, lo quita. SEQ + un pad sigue
  siendo el último paso, ahora al soltarlo. Prueba `app/tests/smk37_loop.txt`.
- **Step locks de efectos, LOW CUT y LFO** (en el FM-1, con las teclas: arriba): pad + fader en su página. Mientras el pad está pulsado, el dial se pone
  violeta con el valor del paso, y un punto blanco marca dónde está el mando. DLY MIX y REV MIX con locks son un envío: el eco del paso sigue
  cuando acaba. Como los demás locks, no se guardan con el patrón. Prueba `app/tests/smk37_locks_fx.txt`.
- **Octava al grabar** (solo SMK-37): en SEQ REC y LIVE REC, OCT- y OCT+ mueven las teclas y no la línea. Prueba `app/tests/smk37_rec_oct.txt`.
- **FM-1: cada botón abre lo suyo** (29/12): HOME (VCF, VOICE), FX (DRIVE, LOW CUT, CHORUS, DELAY, REVERB), LFO (LFO 1, LFO 2),
  EDIT (editor, EUCLID, TURING, PATTERN, SEQ), SEL (patrones) y ENV (escalas); otro toque, la siguiente pestaña. FX y LFO recuerdan la última. **SELECT ya
  no cambia de página: es el TEMPO** (en el editor el paso, y en las listas la lista). WAVE queda solo en ALGO, y SCALE y ROOT, en ENV.
- **FM-1: los patrones en las teclas** (29/12), como los bancos del SMK-37: dos bancos de 64. **SEL** los abre y una blanca carga (sonando,
  al acabar el que suena y sin cambiar el tempo); **SELECT** o las cuatro primeras negras, los 16 a la vista; **PRESETS**, banco A o B; **SEL
  mantenido + teclas**, una cadena de hasta 32 en bucle (no se guarda); **ENV dos veces** borra. **SAVE + una blanca** guarda ahí; si está
  ocupada, la misma tecla otra vez es que sí, y después SELECT da otro nombre. Cada patrón lleva también su sonido. Lo cambiado sin guardar
  vuelve al volver a él, hasta apagar. K1–K4 ahí son los de la última página de HOME, FX o LFO. Prueba `fm1_patterns.txt`.
- **FM-1: SEQ** hace una línea nueva al soltarlo; soltado tras medio segundo (la pantalla dice SEQ MUTATE), **muta** la que hay. Sonando, la
  línea nueva espera al siguiente compás y la mutación, al final del patrón (NEXT); OCT− + REC las anula.
- **FM-1: SEQ mantenido + teclas blancas**, en cualquier página: dos, un **bucle** entre esos pasos, sin tocar STEPS ni el patrón; una lo quita y,
  sin bucle, es el último paso. Como en el SMK-37, no se guarda y otro patrón entra sin él. Prueba `fm1_loop.txt`.
- **FM-1: OPTIONS > PATTERN LOADS**: ALL (de fábrica), el patrón trae su sonido; SEQ ONLY, solo la secuencia. Las OPTIONS guardadas se
  conservan. Prueba `fm1_loads.txt`.
- **La pantalla en el ordenador, en los dos**: pestaña SCREEN del editor web (Chrome o Edge) y, en OBS, con la franja animada dibujada en el
  ordenador (`tools/banda`, un programa por aparato), ahora también la del FM-1 con sus LFO.
- **FM-1, REC: el secuenciador por pasos.** En EUCLID se queda en su anillo; desde lo demás abre el editor. Las 16 teclas blancas son los pasos: un toque pone la nota
  (fuerte: con acento) y otro la quita; mantenida más de 0,4 s, solo se va a ese paso y K1–K4 lo cambian (en EUCLID, con la tecla mantenida; suelta, son los mandos de EUCLID). Prueba `fm1_steps.txt`. **Deshacer pasa de REC a OCT− + REC.**
- **FM-1, ARP: los step locks.** Una tecla blanca mantenida + K1–K4 bloquea el mando de la página para ese paso (ALGO, la onda); HOME, FX y LFO
  cambian de página sin soltarla, y ARP con ella quita sus locks. En las páginas de EDIT la pantalla no cambia: con la tecla mantenida, K1–K4 son
  los de la última página de HOME, FX o LFO, a la vista. Las notas no se tocan. No se guardan con el preset, igual que en el
  SMK-37. Prueba `fm1_locks.txt`. En los dos modos, las cuatro primeras negras son las páginas de 16.
- **FM-1: EUCLID con HITS, STEPS, ROTATE y ACCENTS**, y su anillo; ahí, SEQ hace una línea euclídea. Ya no hay doble toque de SEQ ni LOCK
  (un preset guardado con LOCK entra sin él). Prueba `fm1_euclid.txt`.
- **TURING**: en el FM-1, la tercera pestaña de EDIT, con LOCK, NOTES, RANGE y ACCENTS en K1–K4 (prueba `fm1_turing.txt`). En el SMK-37, la tercera pantalla de SEQ (EUCLID, SEQUENCER, TURING; `<` y `>` también las recorren): las
  notas de la línea, en un bucle que cambia mientras suena, como la Turing Machine de Music Thing. F1 LOCK: al 100 % la
  línea se queda como está; más abajo, cada nota puede cambiarse por otra de la escala (al 50 %, una de cada cuatro; al
  0 %, todas). F2 NOTES: cuántas notas tiene el bucle, 1–16 o ALL; con 5 notas sobre 8 golpes caen en otro sitio cada vuelta.
  F3 RANGE, hasta dónde suben. El ritmo, los acentos, los slides y los step locks no se tocan: va encima de EUCLID. Un
  patrón entra siempre con LOCK al 100 % y NOTES en ALL, lo guardado no cambia y OCT− + REC devuelve la línea de antes.
  Con NOTES se ve el bucle de notas, no los pasos. LOCK, NOTES y RANGE no se guardan; las notas, sí. Prueba `app/tests/smk37_turing.txt`.
- **RATE** (en el FM-1, con SWING, en la página SEQ: K3 y K4), lo que dura cada paso: 1 BAR, 1/2, 1/4, 1/8, 1/8T, 1/16 (el de siempre), 1/16T y 1/32. **SEQ mantenido
  + `<` o `>`** lo hace la mitad o el doble de rápido, en cualquier pantalla; **F4** en SEQUENCER y en el editor recorre los ocho (antes
  F4 era SLIDES en SEQUENCER, que sigue en K8). El tempo no cambia: el delay, los LFO y el reloj MIDI siguen igual, y sigue también al
  reloj MIDI externo. Los pasos van siempre clavados a su rejilla desde PLAY, así que al volver a 1/16 cae a tempo. Se guarda con
  el patrón, en un byte que estaba libre: los de antes entran a 1/16. Pruebas `app/tests/smk37_rate*.txt`.
- **Mandos tras grabar** (solo SMK-37): lo tocado en SEQ REC o LIVE REC conserva sus notas, pero DENSITY puede quitarlas (y las
  devuelve al subir) y ACCENTS y SLIDES ponen los suyos; lo puesto a mano con un pad se queda. **Pad mantenido + K1–K8 y OCT** valen
  también con SEQ REC activo y en el editor. En un paso ligado, acento, slide y octava son de la nota entera. Con más de 16
  pasos sonando, la página no cambia mientras hay un pad mantenido. Prueba `smk37_rec_knobs.txt`.
- **Botones con otro reparto** (solo SMK-37): **PATCH** alterna VCF y VOICE; **PARA**, SEQ y PATTERN (el editor de pasos, con
  OCT− + PARA); **BT** abre la lista de presets y, dentro, carga el que esté marcado (guardar preset, con OCT− + BT, o FADER BANK +
  pad); **SCALE** abre las escalas.
- **SCALE: 46 escalas**. En el FM-1, **ENV** abre y cierra la pantalla: SELECT o K1 recorren la lista y K2 cambia la ROOT (prueba `fm1_scales.txt`). En el SMK-37, botón SCALE. CHROMATIC la primera y detrás siete grupos: ACID, MODES, MINOR, MAJOR, EAST, TENSE y MICRO.
  `<` `>`, F1 o la rueda MOD (en los dos, arriba es el principio) recorren la lista y F2 cambia la ROOT (K6 sigue siendo DENSITY); SCALE otra vez vuelve. Debajo, una octava como la del
  sistema original: en azul la escala, un punto en la tónica, en blanco lo que toca la secuencia y en lila lo que se toca, con el
  nombre de la nota o del acorde. La voz es de una nota: el acorde se ve y sale por MIDI, pero suena la última tecla.
  Las diez de MICRO afinan cada grado en cents (salen escritos en su tecla), también al tocar; por MIDI va el semitono más
  cercano. Un patrón cromático (los clásicos) pasa a las notas más próximas de la escala y vuelve intacto con CHROMATIC. Un patrón
  guardado con una escala nueva no lo leen los firmwares anteriores. Pruebas `smk37_scales.txt` y `smk37_scales_classic.txt`.
- **Las teclas, en la escala** (en el FM-1, parado y en el editor; sonando transportan): una tecla fuera de la escala elegida da la nota más cercana de ella (a igual distancia, la de
  abajo), al tocar, por MIDI, en LIVE REC, SEQ REC, el editor y pad + tecla. La octava de SCALE enseña lo que suena. Con CHROMATIC y
  USER suenan todas. No cambia el MIDI que entra de fuera ni la transposición con el secuenciador en marcha. Prueba `smk37_fit.txt`.
- **USER 1 a 8: las afinaciones del dueño** (solo SMK-37), al final de la lista de SCALE. Se cargan desde el editor web, pestaña TUNINGS:
  se suelta un `.scl` de Scala (con su `.kbm` si lo tiene) o un `.tun`, se elige nombre, octava y hueco, y queda en el teclado (sectores
  0xB2000 y 0xB3000, con copia). Cada tecla tiene su altura; por MIDI sale la tecla. Vacía o borrada, suena CHROMATIC. Un patrón guarda
  el número del hueco, no la afinación. El firmware no trae ninguna de otros. El cálculo es del editor y el firmware solo guarda las 128
  alturas (SysEx 30 a 34, `app/app.c`). Pruebas: `node tests/tunings.mjs` (el lector) y `app/tests/smk37_tune.txt` (el firmware; la
  escribe la primera con `--script`). Para usarlo sin publicar: `python3 -m http.server` en esta carpeta y
  `http://localhost:8000/editor/` en Chrome.
- **CHORD: EUCLID solo en EUCLID** (solo SMK-37): en cualquier otra pantalla hace una línea ACID. En EUCLID no repite los golpes de las
  tres últimas, casi nunca hace 4 u 8 y busca tres notas distintas. Prueba `app/tests/smk37_chord_kind.txt`.
- **CHORD espera al final del patrón** (solo SMK-37): sonando, la secuencia nueva (CHORD) y las mutaciones (CHORD mantenido, NOTE
  REPEAT, OCT− + ARP) entran en el paso 1, con NEXT en ámbar arriba mientras esperan. Parado son al momento, y en una cadena
  también. OCT− + REC las anula. Prueba `smk37_next.txt`.
- **SWING** (solo SMK-37): **SEQ mantenido + K1**, de 50 % (recto) a 75 %; 66 % es el de tresillo. De cada dos pasos, el segundo
  llega más tarde. Vale para pasos de 1/8, 1/16 y 1/32; en los tresillos y en los de 1/4 o más no hace nada. Se ve en la
  carretera de la pantalla de inicio (en ámbar si no está recto) y se guarda con el patrón, como RATE. La rejilla no se mueve:
  el CLOCK OUT y los LFO siguen rectos, y también funciona con reloj externo. Pruebas `smk37_swing.txt` y `smk37_swing_clock.txt`.
- **LIVE REC** (solo SMK-37): **SEQ REC + SEQ PLAY** a la vez. Suena la línea y lo que tocas queda en ella, siempre cuantizado al
  paso más cercano y con la duración que mantengas la tecla, en pasos enteros. Sonando, no la para. Lo que cae sobre otra nota la
  sustituye; los mandos no se graban. Las teclas no transportan mientras dura. CHORD y NOTE REPEAT ponen el acento y el slide de la
  última nota; SEQ + el último Do vacía la línea; REC lo acaba y sigue sonando; PLAY para; OCT− + REC deshace la toma entera. REC
  parpadea, y arriba LIVE REC en rojo. Prueba `app/tests/smk37_live.txt`.
- **Dónde estás, siempre arriba**: junto a la batería, un recuadro del color del tema con el nombre de la página o la pantalla en
  negro (VCF, DELAY, LFO 1, EUCLID, OPTIONS…). A la izquierda queda el nombre del patrón; un mensaje que no quepa lo tapa un momento.
- **Dos generadores, por turnos**: una línea del de siempre (v5, el de VCV) y otra del nuevo (v7, `acid_generate_riff`), que
  hace líneas con un motivo de 4, 8 o 16 pasos que vuelve con el final cambiado. Tiene siete caracteres (hipnótica, con
  huecos, melódica, rodada, saltarina, de notas largas y a contratiempo), y ninguno se repite hasta pasadas cuatro líneas
  suyas. Sus probabilidades parten de sumas sobre las 34 líneas de `classics.h` (`tools/riff_corpus.py` →
  `app/dsp/riff_corpus.h`). La primera versión (v6) salía dos de cada tres veces y el 61 % de las líneas quedaba en una o
  dos notas distintas; ahora, el 21 %, y con el v5 solo, el 33 %. Cada patrón guarda con cuál se hizo, y los de antes no
  cambian. Pruebas `app/tests/riff.txt`, `tests/pattern_riff.c` y `tests/pattern_variety.c`.
- **Clásicos del acid** de fábrica (`app/classics.h`), con nombres guiño: dieciséis en 17–32 en el FM-1, donde no hay nada
  guardado, y 34 en el SMK-37, en su BANK B (B1–B34). Los acabados en A y B son
  las dos líneas de un mismo tema. Los pasos salen de tablas publicadas; el sonido es nuestro. Qué es cada uno y de dónde
  sale, en `docs/clasicos.md`. El SMK-37 suma ocho de Hardfloor y diez más: The Prodigy, Jeff Mills, Nathan Fake, Aphex Twin y Plastikman. Prueba `app/tests/smk37_classics.txt`. **Nadie los ha comparado aún con los discos.**
- **BANK A y BANK B** (solo SMK-37): 64 patrones cada uno. Con KNOB BANK mantenido, OCT- es A y OCT+ es B, y al soltar se
  queda la pantalla; con FADER BANK mantenido, igual, para guardar. OCT± sueltos cambian de dieciséis dentro del banco. El A
  es el de siempre, del usuario; el B trae los clásicos y también se puede grabar. El B se lee directamente de la flash
  (`0xA1000`–`0xB1FFF`, dos copias por grupo de ocho), así que solo gasta 1 KB de RAM. La copia de seguridad por USB
  solo ve el A; el editor web, los dos. Prueba `app/tests/smk37_banks.txt`.
- **fm1-base** pasa de `e07ebca` a `d5d27c6`, con la pantalla de los FM-1 más nuevos.
- Medido en el emulador estricto a 360 MHz, con todos los efectos puestos: 60 % de CPU, frente al 68 % de la 1.6.1.

## Estado (2026-12-01): lo que trae la 1.6.1

- **OPTIONS > FINE TUNING > CUTOFF MIN** (issue #4): el fondo del CUTOFF a 314 Hz (el del 303, de serie: suena igual que
  la 1.6), 60 Hz o 30 Hz; el tope sigue en 2394 Hz. Con 30 Hz, ENV MOD a 0 y el CUTOFF al mínimo queda a −45 dB (medido en
  el simulador): casi se calla, como en una TD-3; del todo no, porque la envolvente del 303 siempre abre un poco el
  filtro. Opción del aparato, no de los presets, así que ningún preset cambia. El registro de OPTIONS pasa a OPT4: los
  OPT3 (1.5, 1.6) y OPT2 se pasan solos (probado cargando la flash real del FM-1 de Javier en el simulador). Prueba
  `app/tests/cutmin.txt`; probado en el FM-1 real.

## Estado (2026-12-01): lo que trae la 1.6

- **Editor web** (`editor/index.html`, en <https://animatek.github.io/FM1-Animatek/atek303/editor/>): el FM-1 por USB
  desde Chrome o Edge (Web MIDI), con el aspecto de los módulos de VCV y sus seis colores. SOUND: los 32 mandos en una
  placa, en los dos sentidos, con un visor que enseña el preset, el mando tocado o el viaje en bici al tempo del FM-1, y
  las teclas PLAY, GENERATE, LOCK, MUTATE y UNDO. STEP EDIT: una hoja de patrón del 303 con las cuatro páginas, que se
  pinta arrastrando. PRESETS: cargar, guardar, renombrar, borrar y ficheros `.atek` / `.atekbank`. Sin editor conectado
  no gasta nada. El protocolo, en `EDITOR-PROPUESTA.md` y en `app/app.c` («the web editor's SysEx»).
- **El editor se adapta al aparato**: pregunta qué hay (MORE, 40) y enseña lo que tenga. En los dos, LOW CUT y una pestaña OPTIONS
  con el menú entero; en el SMK-37, además, RATE, SWING, los dos LFO, EUCLID y TURING (en STEP EDIT), los bancos A y B y TUNINGS. Con la
  1.6.1 del FM-1 sigue como estaba. Un banco de 32 del FM-1 se carga en los 32 primeros del SMK-37. No tiene step locks, y «Play it here» es
  la versión del FM-1. Prueba `app/tests/smk37_editor.txt`.
- **Sin FM-1, suena en el navegador**: «Play it here» arranca en el editor la versión del navegador (la de `play/`, ahora
  con la pieza `midi` de fm1-base: `emu = ["midi"]` en `fm1.toml`) y el editor la maneja con el mismo SysEx. Sus presets
  se guardan en el navegador (los mismos que en «Try it»). Al enchufar un FM-1 el editor pasa a él y el navegador se
  calla: solo editor. Las teclas del ordenador tocan notas (A W S E D F T G… desde C, Z/X la octava). Va también en el
  móvil (toque), en cualquier navegador con AudioWorklet; el FM-1, solo con Web MIDI (Chrome o Edge).
- **La carretera es el patrón**: en el viaje, cada paso es un tramo de las rayas (gris una nota, ámbar un acento, cyan
  un slide, oscura una pausa) y el que suena pasa bajo la bici.
- **Compila desde un clon limpio**: fm1-base es un submódulo (`base/`, fijado en `e07ebca`) y los scripts llevan
  permiso de ejecución, para que The Firmware Hub pueda compilarlo (reproductor VIBE FM).
- **15 presets de fábrica**: a los 12 se suman SNAKE SMILE, ACIDTRAK y MELODIIIEEE202, de la copia por USB del FM-1 de
  Javier del 01/12 (`backups/presets/javier-2026-12-01.bak`). Esa copia solo trae el banco B (huecos 9–16: el A nunca se
  había guardado en su flash); `tools/factory_from_backup.py --base app/factory_presets.h` toma de la cabecera de antes
  el banco que falta y el estado de arranque. Los 15, idénticos byte a byte a los del FM-1; un FM-1 nuevo y el editor
  en el navegador arrancan con ellos.
- Probado en el FM-1 real el 01/12 (M-Flasher, copia doble antes de cada instalación); trece pruebas del simulador
  (`sysex.txt` y `sysex_seq.txt` nuevas) y las del editor contra `fm1-live --usb`.

## Estado (2026-11-30): lo que trae la 1.5

- **Diales**: la página principal enseña K1–K4 en fila, como los mandos bajo la pantalla, cada uno con su arco de
  270° (ámbar K1–K2, azul K3–K4), la aguja y el valor debajo. Fuera la tira de pasos y la nota de la cabecera.
- **El viaje**: encima de los diales, un ciclista con camiseta amarilla (dibujo propio con la idea del Bicycle Day de
  1943) pedalea al tempo del secuenciador, también con reloj externo, por 12 biomas: montaña, taiga, tundra con aurora,
  bosque otoñal, pradera, mediterráneo, desierto, sabana, selva, río, playa y ciudad, unos 16 compases cada uno. Con
  STOP se para.
- **Intro al encender** (3,5 s, cualquier tecla la salta): el ciclista entra y los biomas pasan hasta la montaña, el
  cielo y el terreno llenan la pantalla con ATEK303 y ANIMATEK, y luego se recogen destapando la pantalla normal.
- **Ligero**: la escena a 10 fotogramas por segundo, con formas sin suavizado (6 ms el fotograma en el emulador);
  sonando, la cabecera solo se redibuja al cambiar el preset, PLAY o NEXT, y girar un mando redibuja solo los diales
  (7,5 ms). La primera versión, que lo redibujaba todo en cada semicorchea, acababa colapsando en el FM-1.
- **Colores de los módulos UZZ**: OPTIONS > COLOR son los seis de la paleta de Animatek de VCV (BLUE, ORANGE, GREEN,
  PURPLE, CYAN, ROSE), cada azul de la pantalla pasado al color a la misma profundidad, como en los módulos. Los diales
  van con el tema; el ámbar queda solo para los avisos (NEXT, OVERWRITE).
- **OPTIONS > CONTRAST** (ON/OFF, desde la 1.7.2), para quien ve poco, con cualquier COLOR: negro puro, blanco y ese color.
  Nada se distingue solo por el color: el acento es más alto, el slide acaba en punta, la ligadura es una línea y lo elegido
  va relleno. Los step locks van en violeta (en cian con PURPLE y ROSE). El amarillo de la 1.7.1 es ahora el séptimo COLOR,
  YELLOW; quien tenía CONTRAST pasa solo a YELLOW con CONTRAST ON y SCENE NOTES.
- **OPTIONS > SCENE** (1.7.2): lo que va sobre los diales, RIDE (el ciclista) o NOTES (los 16 pasos con sus notas), con
  cualquier color. El registro de opciones pasa a OPT8; los anteriores se pasan solos.
- **El reloj del ordenador, de paso por el SMK-37** (1.7.3): con CLOCK OUT en ON, lo que llega por USB (pulsos,
  Start, Continue y Stop) sale también por el jack MIDI OUT, y nunca de vuelta por USB. Cada pulso sale 5,8 ms después de
  llegar, con el ritmo que traía. También con SEQUENCER en OFF. Prueba `app/tests/smk37_clock_thru.txt`.
- **OPTIONS > SEQUENCER** (ON/OFF, 1.7.3; pedido en el issue #6): en OFF, un módulo de sonido para otro
  secuenciador. Ni PLAY ni el Start de fuera lo arrancan, las notas que entran suenan siempre y el reloj MIDI solo lleva el
  delay y los LFO (el Start los pone al principio); a los 2 s sin reloj, vuelven a TEMPO. El registro pasa a OPT9. Pruebas
  `app/tests/seq_off.txt` y `smk37_seq_off.txt`.
- **Menú de páginas sin líneas**: las pestañas separadas por puntos, la página en el color del tema y «2/8» a la derecha.
- **El SMK-37 de secuenciador externo**: todo sale a la vez por USB y por el minijack MIDI OUT. Las notas del
  secuenciador (SEQ NOTES OUT, de fábrica; un acento va a velocidad 127 y lo demás a 80; un slide se solapa con la
  siguiente) y el reloj (CLOCK OUT) salen a su tiempo, no por bloques de audio, y la tecla que transporta no suena
  fuera. Con OPTIONS > KNOB CC OUT en ON: K1–K5, 74–78; K6–K8 (DENSITY, ACCENTS, SLIDES), 81–83; con OCT−, TUNE 79,
  WAVE 80 y VOLUME 85; MOD, 1; PITCH, pitch bend; LFO 1 y 2, 20 y 21 (64 en reposo). Un step lock manda el CC de su
  mando justo antes de su nota, y el paso siguiente lo devuelve. F1–F4 no salen, salvo con FADER CC OUT en ON (CC 16–19).
- **MIDI**: el mapa de CC de entrada es el de salida (74 cutoff, 75 reso, 76 env mod, 77 decay, 78 accent, 79 tune,
  80 wave; el 71 ya no hace nada). **OPTIONS > KNOB CC OUT** (apagado de serie): K1–K4 salen por USB como CC 74–77 con
  el valor del parámetro que mueven en su página. Las OPTIONS de la 1.4 se conservan (pasan del formato OPT2 al OPT3).
- Probado en el FM-1 real el 30/11 (M-Flasher, copia doble de la flash antes de cada instalación); once pruebas del
  simulador (`cc.txt` nueva).

## Estado (2026-11-20): lo que trae la 1.4

- **Lector de pantalla** con el [FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) de Charles Vestal
  (issue #1, lo pidió João Durães): conectas el FM-1 por USB, abres la página en Chrome o Edge y oyes lo que sale en
  pantalla, con su voz o con VoiceOver, NVDA, Orca o TalkBack. Dice la página y sus cuatro mandos al cambiar, cada
  mando al girarlo, el editor paso a paso (nota, ACC, SLD, TIE), la lista de presets con su sitio, OPTIONS, la
  pantalla de SAVE, PLAY/STOP y el preset que entra (LOADED, o NEXT si espera al final del patrón). Los avisos dicen
  qué no ha pasado. Palabras en `app/words.tsv` → `words/2c594af1a0.json` en GitHub Pages.
- Probado en el FM-1 real el 20/11 con `fm1_reader.py` mientras se tocaba; prueba nueva del simulador `reader.txt`
  (diez en total) y la auditoría de fm1-reader sin errores.
- Trae también lo de la 1.3 (CLK OFFSET), que no llegó a publicarse sola.

## Estado (2026-11-14): lo que trae la 1.3

- **OPTIONS > CLK OFFSET** (sección MIDI): −40 a +40 ms, de 1 en 1, para cuadrar el secuenciador con un reloj MIDI
  externo. Negativo toca cada paso antes de que el reloj lo pida (con la duración del paso medida y suavizada; el
  primero tras el Start, a su hora); positivo lo retrasa. **De serie −16 ms**: clavado con un Digitakt por TRS.
- Las OPTIONS guardadas de la 1.2 vuelven una vez a sus valores por defecto (el formato cambia: `OPT2`).
- Nueve pruebas del simulador (`clkofs.txt` nueva).

## Estado (2026-11-08): lo que trae la 1.2

- **WAVE es una lista de 14 osciladores**: SAW, SAW+SUB, FAT, DETUNE+SUB, SHINE, METAL, GROWL, BREATH, WILD,
  OCTAVES, OCT UP, FIFTH UP, SQR+SUB y SQUARE. Son las recetas del ATEK303 de VCV y bajos al estilo del Roland
  TB-3 (solo los osciladores), con código propio: una capa antes del filtro con seno afinable, la otra onda con
  salto y desafinado, ruido, ring y cross-mod. SAW y SQUARE en los extremos: los presets de antes suenan igual.
- **ALGO** elige la onda desde cualquier página.
- **Editor**: K1 semitono, K2 octava, K3 ACC/SLIDE, K4 gate; SELECT recorre el patrón entero.
- **EDIT** recorre editor → página SEQ → página PATT; **GLO** abre OPTIONS; LOCK pasa a **OCT− + SEQ**.
- **Lista de presets**: SEL carga al momento (también sonando) y las 16 teclas blancas son presets.
- Probado en el FM-1 real el 08/11 (instalación con `--classic`, presets intactos); ocho pruebas del simulador.

## Estado (2026-11-07): lo que trae la 1.1

- **64 pasos** en cuatro páginas, con el generador v5 de UZZ-VCV-RACK (el mismo patrón que en VCV con la misma
  semilla). SEQ en marcha entra en el siguiente compás; un preset, al acabar el patrón (NEXT en ámbar).
- **Editor por páginas**: SELECT los 16 pasos de la página, K4 la página, K1 gate, K2 octava, K3 semitono,
  OCT− + K4 la longitud (en la 1.2 cambian los mandos, ver arriba).
- **12 presets de fábrica de Javier** (`app/factory_presets.h`, de su copia por USB); un FM-1 nuevo arranca en el 01.
  Pantalla de guardar con OVERWRITE? NO / YES. Copia y restauración por USB (`fm1_backup.py --magic AT64`).
- **OPTIONS** (OCT− + HOME): color, canales MIDI, notas del secuenciador y reloj por USB, y el ajuste fino del
  ATEK303 de VCV (ver «Opciones»).
- **Batería** arriba a la derecha y **limitador** a la salida (+3 a +6 dB de media, sin recorte duro).
- Reloj MIDI externo clavado con el DAW (el paso 2 en el 7.º pulso). En el plugin de fm1-emu el DAW no manda
  reloj (el plugin no convierte el transporte); con el FM-1 real, sí, por USB.
- Todo instalado y probado en el FM-1 real el 07/11; siete pruebas del simulador en `app/tests/`.

## Estado (2026-11-06)

- [x] **Motor portado a C** (`app/dsp/atek_voice.c`): Open303 con nuestros cambios, el oscilador
      ATEK y el filtro de diodos ATEK, en coma flotante simple y sin libm. El filtro elíptico de
      12.º orden de Open303 va como seis biquads, que el `float` sí aguanta.
- [x] **Comprobado contra el original**: −51,5 dB de diferencia y espectros a 0,03 dB (`tests/`).
- [x] **App** (`app/app.c`): teclas mono (legato = slide, pulsación fuerte = acento), OCT−/OCT+,
      K1–K4 en dos páginas (SELECT), SAVE, **PLAY = una línea acid de demostración** y MIDI de
      entrada (notas, CC 71 y 74–79).
- [x] **Compilado**: el toolchain de JieLi está en `~/.jieli` y el SDK AC79 en `~/fw-AC79_AIoT_SDK`.
      El firmware ocupa 100 KB, sin doble precisión emulada.
- [x] **Simulador host**: `app/tests/basic.txt` pasa 15 de 15 comprobaciones (teclas, slide,
      acento, knobs, páginas, octava, guardar y reiniciar, MIDI).
- [x] **Emulador**: suena. Con la demo, el audio usa el **42 % de un núcleo** (AMB-1, un 23 %), y
      el emulador lo corre a **3,6 veces el tiempo real** (AMB-1 a 3,3; X0X a 3,0).
- [x] **Plugin CLAP** recompilado e instalado en `~/.clap/FM-1.clap`. El firmware para cargarlo
      está en `../firmwares/propios/atek303.fwsc`.
- [x] Probado en Bitwig por Javier (fase 1): «suena genial».
- [x] **Fase 2, el secuenciador** (ver abajo).
- [x] Javier confirma que DENSITY y compañía en tiempo real se quedan así («es más divertido»).
- [x] **Fase 3: efectos y editor de pasos** (ver abajo).
- [x] **Probado en un FM-1 real** (06/11): instalado con `terceros/fm1-base/tools/fm1_install.py --classic`
      después de copiar la flash entera; Javier: «funciona genial». En Linux, siempre `--classic`: la instalación
      rápida se quedó al 2 % («USB LOST»).
- [x] HOME recorre VCF, VOICE, PATT y SEQ (probado en el FM-1 real).
- [x] **1.0** (`FM-1_330010000`): entra desde la V15 y desde otro firmware (AMB-1), y se sale de él. Ficha del hub en
      `../fmhub.json`, portada en `art/cover.jpg`. Release: `./build.sh --release X.Y` y el `.fwsc` a la release de GitHub; la web, con `./build.sh --web` y `tools/site_pages.py` sobre `gh-pages`.
- Es **nuestro firmware base**: se queda así, sin más motores (los de Plaits y la caja de ritmos, aparte).

### Arreglo en el emulador (local, en `terceros/fm1-emu`)

La capa de hardware de fm1-base (felucca-bsp) del 06/11 comprueba que el PLL de audio tenga los
valores con los que lo deja el arranque de M-VAVE antes de encender el sonido
(`fm1_audio_init_checked`, en `bsp/boards/fm1/fm1_audio.h`). El emulador no los imitaba (leía 0),
así que **cualquier firmware compilado hoy sobre fm1-base salía mudo en el emulador** (la
plantilla y AMB-1 compilados aquí también), aunque en un FM-1 real suene. Se arregló en
`crates/fm1-soc/src/lib.rs` (región Ana: `0x119A0` y `0x119A4` devuelven los valores de fábrica
mientras nadie los escriba). Es un cambio local en código de otros: conviene mandárselo a Joakim
Eriksson como issue o PR. Si se vuelve a clonar el emulador, hay que aplicarlo otra vez.

### Notas del banco de pruebas

- `fm1-emu` (sin JIT) acepta notas MIDI con `--keys "T:midi:90247f"`, y así se midió la CPU.
- En `--keys`, los encoders del emulador van con otra numeración que `plat.h`: el encoder PRESETS es `enc6`.
- En `fm1-live --bench`, la entrada por guion (MIDI, botones) no le llegó a ningún firmware, ni a
  X0X: para medir se compiló una variante con la demo arrancando sola.

## Fase 2: el secuenciador (2026-11-06)

El generador de patrones del ATEK303 SEQ de **UZZ-VCV-RACK** (`src/AcidPattern.hpp`, `AcidCorpus.hpp` y lo
que usa de `AcidGen.hpp`: la versión 5, de 64 pasos y calibrada con un corpus de líneas acid), portado a
C en `app/dsp/acid_pattern.c`. Es el mismo algoritmo, con los mismos flujos de azar: **una semilla da
exactamente el mismo patrón en VCV y en el FM-1**. Comprobado con `tests/pattern_golden.cpp` (el C++
original) contra `tests/pattern_port.c`: 7.680 patrones (6 ajustes × 8 escalas × 4 longitudes —64, 32,
16 y 7— × 40 semillas), cada uno con 6 mutaciones y su rejilla, salen idénticos byte a byte (61.440
líneas), también con la `fm_powf` de fastmath que usa el FM-1:

```sh
cd tests
g++ -std=c++17 -I../../../VCV-Rack/UZZ-VCV-RACK/src pattern_golden.cpp -o build/pattern_golden
gcc -std=c99 -I../app/dsp -I../base/include pattern_port.c ../app/dsp/acid_pattern.c -o build/pattern_port
./build/pattern_golden > build/golden.txt && ./build/pattern_port > build/port.txt && cmp build/golden.txt build/port.txt
```

(Hasta el 2026-11-07 era la versión 4 del repo `ATEK303`, de 16 pasos.)

El paso, el gate, el tie y el slide siguen `Atek303Seq::process` con la voz pegada (el slide lo
hace la voz). La resolución es de 32 muestras (0,7 ms).

**Controles**

| | |
| --- | --- |
| PLAY | arranca o para (reloj interno; con reloj MIDI, lo sigue: start, stop, continue, 6 ticks por paso) |
| HOME | VCF (CUTOFF, RESO, ENV MOD, DECAY) y VOICE (ACCENT, TUNE, GATE: la duración de las notas del secuenciador) |
| FX | DRIVE, LOW CUT, CHORUS, DELAY y REVERB |
| LFO | LFO 1 y LFO 2: DEPTH, WAVE, RATE, DEST |
| EDIT | **editor** (NOTE, OCTAVE, ACC/SLIDE, GATE), **EUCLID** (HITS, STEPS, ROTATE, ACCENTS), **TURING** (LOCK, NOTES, RANGE, ACCENTS), **PATTERN** (DENSITY, RANGE, ACCENTS, SLIDES) y **SEQ** (STEPS, TEMPO, RATE, SWING) |
| SEL | los **patrones**: las blancas cargan, SELECT los 16 a la vista, PRESETS el banco, SEL mantenido + teclas la cadena; otra vez, vuelve. En la lista de presets, carga |
| REC | el secuenciador por pasos, en el editor o en EUCLID: las 16 blancas ponen y quitan la nota de su paso; mantenida, K1–K4 lo cambian |
| ARP | step locks, en cualquier página: blanca mantenida + K1–K4. ARP con ella, fuera sus locks |
| SEQ | al soltarlo, una línea nueva (en EUCLID, euclídea). Sonando, **espera al siguiente compás** (16 pasos; NEXT en ámbar mientras). Soltado tras medio segundo, muta la línea (ritmo, notas, acentos y slides), al final del patrón. + una blanca, el último paso; + dos, un bucle |
| ENV | las escalas (SELECT o K1 la escala, K2 la tónica); otra vez, vuelve. En los patrones y en la lista, dos veces borra |
| OCT− + REC | deshace la última línea mutada o edición |
| SELECT | el **TEMPO** en cualquier página; en el editor mueve el paso, y en una lista, la lista |
| GLO | **OPTIONS** (color, MIDI, ajuste fino); GLO otra vez, o cualquier botón menos OCT−, las cierra |
| ALGO | **WAVE** desde cualquier página: SAW, las combinaciones de la capa extra, SQUARE |
| teclas | parado: tocan la voz. Sonando: **transportan** (la tecla es la nueva raíz, como en un 303) |
| SAVE | + una blanca: guarda ahí knobs, patrón, semilla, mutaciones, tempo, raíz y octava |

Abajo, siempre, una tira de 16 pasos con los colores del editor acid de VCV y el paso en curso
enmarcado.

**64 pasos (2026-11-07)**, como el ATEK303 SEQ de UZZ-VCV-RACK: cuatro páginas de un compás. STEPS
va de 1 a 64 (32 = dos páginas). La tira y el editor enseñan la página que suena (sonando), la del
cursor (en el editor) o la primera (parado); con más de 16 pasos, cuatro marcas encima de la tira
dicen qué página se ve (azul) y cuáles existen (gris). El editor pasa de página al llevar el cursor
más allá del paso 16. Los presets ocupan ahora 4 objetos de la memoria (8 en cada uno: 0xD8000,
0xDA000, 0xD4000 y 0xD6000) y su formato cambió (`AT64`): los guardados antes no se cargan.

**Arranque** (valores de Javier, 2026-11-07): CUTOFF 369 Hz, RESO 80 %, ENV MOD 4 %, DECAY 707 ms;
DENSITY 100 %, RANGE 80 %, ACCENTS 51 %, SLIDES 44 %; el primer patrón crece de esos knobs.

**Diferencia a propósito con VCV:** en el módulo, DENSITY, RANGE, ACCENTS y SLIDES solo cuentan en
el siguiente GENERATE. Aquí, al girarlos, **el patrón vuelve a crecer desde la misma semilla**
(el algoritmo v4 está hecho para eso: subir la densidad solo añade notas). Se pierden las
mutaciones hechas. Si no convence, se vuelve al comportamiento de VCV en una línea.

**Comprobado:** el simulador host pasa 25 de 25 (teclas, PLAY, avance de pasos, GENERATE, mutar,
deshacer, LOCK, transportar, tempo, guardar y reiniciar). En el emulador suena con PLAY y con reloj
MIDI externo (arranca con start, avanza con los ticks y para con stop). Firmware de 110 KB y CPU como
en la fase 1 (el secuenciador apenas pesa).

**Límite conocido:** el MIDI se lee una vez por bloque de audio (5,8 ms), así que con reloj externo
el paso puede llegar hasta 5,8 ms tarde. Si se nota, se reparte la lectura dentro del bloque.

## Fase 3: efectos y editor de pasos (2026-11-06)

**Efectos** (`app/dsp/fx.c`), la cadena clásica del acid, de mono a estéreo: **DRIVE** (OVERDRIVE,
RAT o FUZZ, con antialias en el clipper, TONE y LEVEL) → **MOD** (CHORUS o FLANGER) → **DELAY**
ping-pong sincronizado al tempo (1/16 .. 1/4.; cada repetición más oscura; al girar TIME dobla el tono
como una cinta) → **REVERB** (hasta la 1.6.1, la placa de Dattorro, con el tanque modulado y pre-delay). Las páginas,
en el orden que pidió Javier: 5 DELAY, 6 CHORUS, 7 DRIVE, 8 REVERB (el sonido sigue el orden de arriba);
el botón FX salta a ellas. Todos salen apagados (MIX a 0). Probados solos en el ordenador
(`tests/fx_render.c`): estables al máximo, sin NaN, y la reverb decae siempre (DECAY topa en 0,9).
Memoria: 204 de 336 KB de la zona de buffers (hasta la 1.6.1, 326).

Desde la 1.7 (antes, solo el SMK-37) hay además **CRUSH** (cuarto DRIVE) y **PHASER** (tercer tipo de CHORUS), a partir de los de Fune
(`app/dsp/fune_fx.h`, MPL-2.0), y un delay de hasta 1,2 s por lado: sus líneas van a media velocidad.

Y la reverb es otra: la **ROOM de Fune**, de Leo Kuroshita (`app/dsp/room.c`, MPL-2.0; los cambios, en su
cabecera). Estéreo, en 16 bits y 17 KB en vez de 142. Los mandos son DECAY (0,2 a 4 s), DAMP, SIZE y MIX; SIZE ocupa el sitio
de PRE-DELAY, así que los presets cargan igual.
CPU en el emulador con todo puesto: alrededor del 60 % de un núcleo sonando (la voz sola, ~42 %).

**Editor de pasos** (botón EDIT): un piano roll de una octava con las filas UP, DOWN, GATE, ACC y
SLIDE debajo, como la hoja de patrones del 303 (la idea de Javier, con una captura de un editor de
referencia). Desde el 2026-11-08, como pidió Javier: **SELECT** mueve el cursor por todo el patrón
(la página a la vista lo sigue; al final vuelve al paso 1); **K1** la nota de semitono en semitono,
**K2** la octava (UP / DOWN), **K3** ACC / SLIDE (nada, ACC, SLIDE, los dos), **K4** el gate (REST,
NOTE, TIE); **OCT− mantenido + K4** cambia STEPS (1–64) sin salir del editor, y OCT− solo baja la
octava al soltarlo. Una tecla pone la nota del paso y pasa al siguiente (con el secuenciador parado,
además suena); OCT− + REC deshace; EDIT pasa a EUCLID y HOME sale a VCF. Una nota fuera de la escala pasa la
escala a CROMÁTICA sin perder ninguna altura. La edición vuelve al patrón con `acid_import` (el
`importRendered` del C++; 2.000 patrones van y vuelven sin cambios, `tests/pattern_import.c`).
**Ojo:** GENERATE rehace el patrón y borra lo editado (OCT− + REC lo recupera si fue lo último). DENSITY, RANGE,
ACCENTS y SLIDES lo hacían hasta la 1.6.1; desde la 1.7, no.

Pruebas del simulador: `app/tests/basic.txt` (25), `fx.txt` y `editor.txt`, todas pasan.

## Movimientos grabados (quitados el 2026-11-06)

Se probaron parameter locks (REC grababa por paso y había una vista de carriles con barras), pero a Javier no le
convencieron y se quitaron el mismo día. El código, por si se retoma, quedó fuera del repo en el scratchpad de la
sesión; con la descripción del changelog se puede rehacer.

## Opciones (OCT− + HOME)

**OCT− + HOME** (OCT− mantenido y HOME) abre **OPTIONS**; HOME (o cualquier botón menos OCT−) la cierra y la
guarda. HOME solo sigue pasando de página, aunque se mantenga; OCT− solo baja la octava al soltarlo. SELECT elige la línea y K1–K4 cambian el valor. Las opciones son del aparato, no de los presets:
van en su propio objeto (`OBJ_OPTIONS`, 0xDE000), no se guardan con un preset ni entran en la copia por USB.

- **DISPLAY · COLOR:** ANIMATEK (los azules de VCV) o los temas de fm1-base: GREEN, AMBER, CYAN, RED y MONO. Los
  colores del editor (nota, tie, acento, slide) salen del tono del tema.
- **MIDI:** canal de entrada (ALL o 1–16: notas y CC de otro canal se ignoran; el reloj siempre entra), canal de
  salida (1–16, para las teclas y el secuenciador), **SEQ NOTES OUT** (las notas del secuenciador por USB: acento
  con velocidad 127, el resto 80; un slide manda la nota nueva antes de soltar la anterior) y **CLOCK OUT** (con
  el reloj interno, Start, Stop y 24 pulsos por negra; con reloj externo no manda nada) y **CLK OFFSET** (−40 a
  +40 ms, −16 de serie: con reloj externo, negativo adelanta cada paso y positivo lo retrasa; se afina de oído
  contra la caja de ritmos).
- **FINE TUNING:** el menú «Fine tuning» del ATEK303 de VCV, con sus mismos valores: anchura de pulso, caída de la
  cuadrada, esquina y caída de la sierra, drive del filtro, tiempo de slide, auto-legato, saturación del OTA y de
  salida, deriva analógica y unidad. Por defecto, los del modelo «circuit», que es como sonaba hasta ahora.

## Batería

Arriba a la derecha, en la cabecera: tres rayas con lo que queda (ámbar si está vacía) y la pila en azul
cuando el USB da corriente (no hay línea del cargador: con USB no se sabe la carga). La nota que suena va a
su izquierda. En la web no sale (no hay batería). Sin probar en el FM-1.

## Colores

La paleta de los módulos Animatek de VCV (`../../VCV-Rack/UZZ-VCV-RACK/src/ui/CommonWidgets.hpp` y `AcidEditor.hpp`):
fondo pizarra #16181C, valores en el azul de las pantallas #5DB7FF, barras y selección en el azul del logo #2C7FFF,
rótulos #9AA2B5, grises #2C2C2C y #5A5A5A. La tira de pasos y el editor usan los colores del editor acid: nota
#2C7FFF, tie #1E4E9C, acento #CFE6FF, slide #00C2FF y octava #7F9CC4. Van en `animatek_palette()`, que pisa la
paleta de fm1-base al empezar la interfaz.

## Navegador de páginas

Al pie de las páginas de knobs hay una barra con 5 pestañas que se desplaza con la página (VCF, VOICE, PATT,
SEQ, DELAY, CHOR, DRIVE, REVRB). La actual va recuadrada en el azul del logo, como en la referencia que mandó Javier,
y hay flechas cuando quedan páginas a un lado. La tira de pasos queda justo encima.

## Presets (2026-11-06)

Desde la 1.7, 128 en dos bancos de 64 en los dos aparatos (los 32 del FM-1 de antes son A01–A32), 8 en cada objeto de la memoria de fm1-base (con copia A/B y CRC: un corte de
luz a mitad de una escritura no los pierde). Cada preset guarda todo menos la página: patrón (con su
semilla y mutaciones), voz, efectos, pasos, escala, raíz, tempo, octava y LOCK.

- **SAVE**: en la 1.7, los patrones y una tecla (arriba). Hasta la 1.6.1 abría la **pantalla de guardar** (como la del FMini-1): el hueco (de 32) con EMPTY u
  OVERWRITE y el nombre. Se abre en el preset cargado (en la lista, en el hueco del cursor; sin
  ninguno cargado, en el primer libre). **PRESETS** cambia de hueco (el nombre sigue al del hueco),
  **SELECT** da otro nombre acid aleatorio de dos palabras («SQUELCH TRIP», «SNAKE LOOP»…), **SAVE**
  guarda y **cualquier otro botón cancela**. En un hueco ocupado pregunta **OVERWRITE?** con NO / YES
  (NO de entrada; se cambia girando cualquier encoder; SAVE confirma, y con NO vuelve atrás). También
  guarda el estado con el que arranca.
- **Encoder PRESETS**: el primer giro abre la **lista de presets** (los 128 huecos, 8 a la vista) en el
  cargado; los siguientes mueven el cursor y cargan el preset que pisan: **parado, al momento;
  en marcha, al acabar el patrón**, como en un 303 (pasa al paso 1 del nuevo; mientras espera, la
  lista y la cabecera dicen **NEXT** en ámbar). Si se elige otro antes, entra el último. En la lista
  (SEL encendido): **SEL** carga el del cursor **al momento**, también sonando; las **16 teclas
  blancas** son los 16 presets donde está el cursor, con el cargado encendido y los
  guardados a media luz, y una pulsación lo carga al momento.
  **ENV dos veces** (en 2 s) borra el seleccionado, porque la primera solo avisa; **SAVE** abre los
  patrones ahí, para guardar; **HOME** la cierra. Si no se toca, se cierra sola a los 6 s.

**De fábrica (2026-11-07)**: un FM-1 sin presets guardados arranca con 8 en los huecos 1–8 (tabla
`FACTORY` en `app.c`; el patrón sale de una semilla fija con los knobs del preset, igual en todos los
FM-1). Solo se ponen donde la memoria no tiene nada: un FM-1 que ya guardó presets no los recibe, y
uno borrado no vuelve.

**Los presets de Javier como los de fábrica.** Se hacen en el FM-1 y se sacan con la copia por USB
(fm1-base, `backup = true`, magic `AT64`):

1. En el FM-1 con ATEK303, guardar los presets en los huecos que se quiera (y borrar los que sobren).
   Un FM-1 nuevo arranca **en el preset 01** (si el 01 está vacío, en el estado del último SAVE).
2. Pararlo (PLAY apagado) y, con el cable puesto:
   `python3 base/tools/fm1_backup.py backup mis-presets.bak --magic AT64`
   (en el venv con mido y python-rtmidi, como `fm1_install.py`). La copia es también la de seguridad
   de esos presets; `restore` la devuelve (pide confirmación en la pantalla: SEL sí, HOME no).
3. `python3 tools/factory_from_backup.py mis-presets.bak` escribe `app/factory_presets.h` (lista los
   presets que lleva). También lee una imagen de flash de 1 MiB (la del simulador, `flash_dump`).
   `--drop 19` deja fuera un hueco guardado sin querer (vacío en un FM-1 nuevo).
4. `./build.sh` (y `--web`): con esa cabecera, los huecos y el arranque salen de ahí y la tabla
   `FACTORY` deja de usarse. Borrar la cabecera vuelve a la tabla.

Probado en el simulador: presets hechos y uno borrado → `flash_dump` → cabecera → un FM-1 nuevo
arranca con esos presets, sin el borrado, y con el estado guardado. La cabecera vale para el FM-1 y
la web; el simulador de `--host` se queda con la tabla, porque las pruebas de `app/tests/` cuentan
con ella.

**Los de fábrica ahora son los de Javier** (copia del 2026-11-07, el 19 fuera con `--drop`): 1 COSMIC
TRAX, 2 MELTED BOX, 3 ELECTRIC PULSE, 4 ACID TRAX, 5 DUB ACID, 6 HYPER BLOB, 7 FUZZY SNAKE, 8 SPACE
MELT, 9 LASER PULSE, 10 BUBBLE ZAP, 11 BENT LINE, 12 SQUELCH GOO. La tabla de abajo es la de `app.c`,
la que queda sin cabecera:

| # | Nombre | Escala / raíz | BPM | Carácter |
| --- | --- | --- | --- | --- |
| 1 | ACID CLASSIC | ACID / C | 125 | saw, reso alta, delay 1/8. |
| 2 | SQUARE SQUELCH | ACID / D | 130 | square, reso al límite, overdrive |
| 3 | RUBBER BASS | MEN / A | 120 | grave y redondo, poca reso, seco |
| 4 | PHRYGIAN RAT | FRIG / E | 135 | RAT |
| 5 | DUB ACID | DOR / G | 118 | delay 1/4. largo, reverb, chorus |
| 6 | HYPER ACID | ACID / C | 145 | denso, muchos slides, fuzz |
| 7 | FLANGE WORM | BLUE / F | 128 | square con flanger |
| 8 | SPACE MELT | ARM / B | 100 | decay largo, chorus, delay y reverb |

Pruebas: `app/tests/steps64.txt` (64 pasos, páginas, mutación por página, preset en el hueco 32
tras reiniciar) y `app/tests/presets.txt` (los 8 de fábrica, guardar, cambiar, recargar, sobrescribir,
reiniciar, y el cambio en marcha que espera al final del patrón).

## Recuperación

Viene de fm1-base y no hay que hacer nada:
- **Modo seguro**: si el firmware falla o se cuelga dos veces al arrancar, entra solo en un modo sin
  sonido con el USB activo; ahí PLAY lo reintenta y REC entra en el modo de actualización del chip.
- **REC pulsado al encender**: el modo de actualización del chip (el disco «WL82 UBOOT» de las
  herramientas de rescate, ver `../docs/03-rescate.md`).
- **La vía de actualización por USB** sigue viva con el firmware en marcha: cualquier instalador o The
  Firmware Hub pueden poner otro firmware o el oficial.

## Pantalla de arranque

La carita acid en azul Animatek, la imagen de Javier (`art/splash-smiley.png`). Para cambiarla:
sustituir el PNG y `python3 tools/make_splash.py` (genera `app/splash_img.h`, 16 colores en tiradas,
unos 10 KB). Se dibuja en `app_splash()`.

## Ojo con la CPU

Medido en el emulador: el 42 % de un núcleo, contando instrucciones (los ciclos reales del FPU
pueden subirlo algo). Cabe, pero es una voz cara: el 4× de sobremuestreo con cinco `tanh` por
muestra. Si hace falta sitio para el secuenciador u otra voz, por orden: tanh más barata,
coeficientes del filtro cada 2-4 muestras y sobremuestreo 2×, comparando cada cambio con la prueba.

## Carpetas

```
app/            la app (fm1-base la compila con su plataforma)
  app.c, app.h  teclas, knobs, pantalla, MIDI, ajustes
  dsp/          el motor: atek_voice.c/.h, y la licencia de Open303
  fm1.toml      nombre, identidad del paquete, opciones de compilación
tests/          la comparación con el original: ref_render.cpp (C++), port_render.c, comparar.py
base -> ../terceros/fm1-base
build.sh        ./build.sh (firmware), --host (simulador), --web (emulador del navegador)
```

## La prueba de parecido

```sh
cd tests && mkdir -p build
A=/mnt/SPEED/CODE/VCV-Rack/ATEK303
g++ -std=c++17 -O2 -w -I$A/thirdparty/open303 -I$A/src -I. -o build/ref_render ref_render.cpp $A/thirdparty/open303/*.cpp -lm
gcc -std=c99 -O2 -ffp-contract=off -I../app/dsp -I../base/include -I. -o build/port_render port_render.c ../app/dsp/atek_voice.c -lm
cd build && ./ref_render ref.wav && ./port_render port.wav && python3 ../comparar.py ref.wav port.wav
```

Cada cambio del motor tiene que seguir pasando esta comparación (o explicar por qué no).

## Plaits en el WAVE (aparcado el 2026-11-06 por decisión de Javier; el plan, por si se retoma)

Plan del prototipo, ya investigado:
- **Fuente:** el Plaits que lleva GATOR (`terceros/fm1-gator/third_party/eurorack`, MIT, commit 08460a69). Su único cambio útil:
  `kSampleRate = FW_FS_HZ` en `plaits/dsp/dsp.h`; nosotros daremos `FW_FS_HZ = 44100` con un `fw_rate.h` propio.
- **Modelos:** VA, WAVESHAPE, FORMANT (grain), HARMONIC (additive) y WAVETABLE. Ninguno lleva envolvente propia.
- **Compilación:** fm1-base no compila C++. Hay que añadir a nuestra copia local de `tools/build.py` una opción `cxx`:
  `pi32v2/bin/clang++` con las flags de GATOR (`-mcpu=r3 -mfprev1 -O2 -std=gnu++11 -fno-exceptions -fno-rtti
  -fno-threadsafe-statics -fno-use-cxa-atexit -nostdinc++ -ffunction-sections -fdata-sections`), y en el host con `c++`.
  Hacen falta unos shims propios, escritos por nosotros (GATOR los tiene en GPL-3.0-only): `<algorithm>` (min, max,
  swap, fill, copy, sort), `<cmath>` y `<new>` (placement new), además de `__cxa_pure_virtual`.
- **Integración en la voz:** Plaits a 44,1 kHz en bloques de 12. Su salida (×0,5) sustituye a `osc_sample()`, subida
  a 4× por interpolación lineal, antes del filtro de diodos. La nota sale de `inst_freq` en cada bloque (así el slide
  sigue funcionando).
- **Pantalla:** página OSC nueva en la posición 3 (MODEL, HARMONICS, TIMBRE, MORPH). WAVE muestra la misma lista. Al
  insertar la página cambian los índices: FX pasa a las páginas 5-8 → 6-9, y hay que actualizar las pruebas. Cambia
  el formato de los ajustes, así que los presets anteriores se pierden (avisar a Javier).
- **Medir:** la CPU en el emulador con la demo y todos los efectos (`--keys "700-800:PLAY"`, variante con los efectos
  activados). Ojo: según el código de fm1-base, el FM-1 corre a 360 MHz y el emulador a 240.
