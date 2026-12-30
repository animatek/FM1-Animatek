# M-VAVE SMK-37 PRO: el protocolo de Midi Suite

El SMK-37 PRO es un teclado controlador de M-VAVE (USB `4353:b64b`), de la misma casa que
el FM-1. Llegó el 2026-12-10. Lo que sigue sale de **capturar el USB** mientras Midi Suite
2.0.1 lo editaba en Windows (11/12/2026). No se ha leído código de M-VAVE.

## Por qué no va en Wine

En Linux el teclado aparece bien: clase de audio, MIDI de clase y tres puertos ALSA
(`SMK-37 Pro-Private`, `-Master` y `-MCP`). Los programas de Windows no lo encuentran bajo Wine:

- **M-UPGRADE 3.11** busca los aparatos con `upgrade_core.exe ks-scan`, que tira de
  **Kernel Streaming** de Windows, y Wine no lo tiene: el escaneo acaba con `endpoints=0`
  y el programa dice «Compatible devices found: 0». Después actualiza por **HID** (OTA de
  JieLi, según las cadenas del ejecutable).
- **Midi Suite** tampoco ve puertos bajo Wine.

En una VM de Windows con el teclado pasado por USB van los dos. Esa misma VM es la que deja
capturarlo desde Linux.

## Cómo se capturó

El teclado pasado a la VM sigue pasando por el `usbmon` del anfitrión:

```sh
sudo modprobe usbmon
sudo setfacl -m u:$USER:r /dev/usbmon7     # el bus del teclado (lsusb); se pierde al reiniciar
python3 smk37/herramientas/usbcap.py 7 7 captura.pcap    # bus, dirección del aparato
python3 smk37/herramientas/usbmidi.py captura.pcap > captura.txt
python3 smk37/herramientas/decode.py captura.txt
```

`usbcap.py` lee `/dev/usbmonN` sin `dumpcap` y escribe un pcap normal (lo abre tshark o
Wireshark). Las dos capturas (`smk37/capturas/`) no están en el repo:

| Captura | Qué se hizo en Midi Suite, por orden |
| --- | --- |
| `midisuite-1.pcap` | Preset 2: Pad 4 canal 10→1; Pad 4 nota 43→60 (flecha, de uno en uno); color del Pad 4; Glob PadCurve 4→1; Save |
| `midisuite-2.pcap` | Preset 2 otra vez; Pad 1 y Pad 5 a canal 1; preset 1 y Pad 4 a canal 6; un knob a canal 7; Fader 5 a CC 100 |

## El formato: el mismo que el FM-1

Es el SysEx de M-VAVE que ya conocíamos del FM-1 (`fm1_open/sdk/WebUpdate.js`, `pack7` y
`frame`):

```
F0  pack7( 00 59  orden  len_lo len_hi  00  datos…  suma )  F7
```

- `pack7` mete los bytes de 8 bits en un **flujo de 7 bits**, el bit bajo primero (no en
  grupos de 7 con un byte de bits altos). En el cable se ve `F0 00 32 …`.
- `suma` = `~(suma de datos) & 0xFF`: los datos más la suma dan `0xFF`. Cuadra en los 118
  mensajes distintos de las dos capturas.

### Órdenes

Los datos llevan siempre **zona (1 byte), dirección (4, el byte bajo primero) y longitud
(3)**; en una escritura van detrás los valores.

| Orden | Sentido | Qué hace |
| --- | --- | --- |
| `0x23` | PC → SMK | leer `longitud` bytes; la respuesta repite la cabecera de 8 bytes y trae los datos |
| `0x22` | PC → SMK | escribir; con longitud 0 en la zona `05` (dirección 0) es **guardar** (botón Save) |
| `0x00` | SMK → PC | respuesta a una escritura: `00` = bien |

Midi Suite lee **cada segundo** los 100 bytes de la zona `04`. Los trozos de lectura son de
1009 bytes (`0x3F1`) como mucho.

### Zona `04`: globales (100 bytes)

| Byte | Qué | Cómo |
| --- | --- | --- |
| 0 | preset activo | contando desde 0 (`01` = Presets 2); al cambiarlo, Midi Suite relee el preset |
| 1 | PadCurve | desde 0 (curva 4 = `03`) |
| 2 | KeyCurve | desde 0 (3 = `02`) |
| 3 | PitchStep | `01` en pantalla 1 |
| 4 | PadAftertouch | `01` = encendido |

El resto, sin identificar.

### Zona `05`: presets

Cada preset ocupa **`0x49E3` bytes (18 915)**: el preset N (desde 0) empieza en
`N × 0x49E3`. Las direcciones de abajo son relativas al principio del preset.

**Pads**: 16, de **74 bytes** (`0x4A`), el primero en `0x117`:
`pad n → 0x117 + 74 × (n − 1)`.

| Byte | Qué |
| --- | --- |
| +0 | canal, desde 0 |
| +1 | nota |
| +2 / +3 | velocidad mínima / máxima |
| +4 +5 +6 | color R G B |
| +7 | LED (`FF` = 255) |

Comprobado con los dos presets leídos enteros: los 16 pads cuadran (notas 40–43, 48–51,
36–39 y 44–47; el Pad 4 del preset 2 con lo que se le cambió en la primera captura).

**Knobs y faders**: solo dos direcciones, de un cambio cada una.

| Dirección | Qué | Valor |
| --- | --- | --- |
| `0x0E8` | canal de un knob (no se apuntó cuál) | `06` = canal 7 |
| `0xA6C` | CC del Fader 5 | `0x64` = 100 |

## Ojo

- **Midi Suite escribe en varios pads a la vez**: los pads tocados antes siguen
  seleccionados. En la segunda captura el cambio del Pad 1 fue también al Pad 3, y el del
  Pad 4 del preset 1 a los pads 1, 3, 4 y 5. Esos pads cambiaron de verdad en el teclado.
- El color «rojo» de la primera captura salió como `70 DB 44` (verde) en el Pad 4; el rojo
  `FF 00 00` está en el Pad 3. Sin aclarar cómo.

## Falta

- Lo que ocupa cada knob y fader (el paso entre uno y otro) y el resto de cada preset: se
  puede sacar de los dos presets volcados en `midisuite-2.pcap` sin otra captura.
- El resto de los globales y qué son los puertos Private, Master y MCP.
- El actualizador: M-UPGRADE va por HID y no se ha capturado. **No se flashea el teclado**
  sin decidirlo Javier, y la primera vez sería con M-UPGRADE en la VM y la captura en marcha.
- Que `smk37.py` lea los presets enteros y escriba más cosas que el color de los pads.
- Si lo escrito sin Save sobrevive a apagar el teclado.

## Leerlo desde Linux: `smk37/smk37.py`

```sh
python3 smk37/smk37.py globales           # preset activo, PadCurve, KeyCurve, PitchStep, PadAftertouch
python3 smk37/smk37.py globales --crudo   # y los 100 bytes
```

Solo lee: manda la orden `0x23` por el puerto `SMK-37 Pro-Private` con `amidi` y nunca la
`0x22`. La petición sale idéntica, byte a byte, a la de Midi Suite. Probado el 11/12/2026
con el teclado devuelto a Linux: los globales coinciden con lo último que se hizo en Midi
Suite (preset 1, PadCurve 1).

```sh
python3 smk37/smk37.py colores --aleatorio                # un color al azar en cada pad del preset activo
python3 smk37/smk37.py colores --restaurar backups/smk37/colores-preset1-….json
```

`colores` escribe: antes guarda los colores de ahora en `backups/smk37/` (fuera de Git), manda
un `0x22` por byte, como Midi Suite, espera el OK de cada uno y relee los pads al final. **Hay
que mandar los mensajes de uno en uno**: tres seguidos en el mismo envío de `amidi` y el
teclado no contesta a ninguno. No manda Save. Probado el 11/12/2026 en el preset 1: 48
escrituras confirmadas y la relectura igual a lo enviado; tarda unos 20 s. Los pads se
encienden con los colores nuevos al momento (visto por Javier).

## Firmwares de la comunidad en el SMK-37 (11/12/2026)

El SMK-37 lleva **el mismo chip que el FM-1** (JieLi AC791N), el mismo cargador y la misma clave:
solo cambia el cableado del panel y el mapa de la flash. Por eso un firmware del FM-1 corre en él
cambiando su «capa de placa». Pero **un `.fwsc` del FM-1 no vale**: cada paquete lleva la identidad
de su modelo (`SMK-37 Pro_9xx`, `SMK-37 Elite_…`, `MKE-P37_…`) y los instaladores rechazan el de otro.
Para el Pro de Javier, solo paquetes Pro (también sirven para el Donner Starrykey 37 Play).

Fuentes: la sección <https://thefirmwarehub.com/smk37/> (40 firmwares) y el instalador de genkigenki
<https://genkigenki.github.io/smk37/>.

### Descargados

En `firmwares/SMK37 PRO/descargas/` (fuera de Git): **37 paquetes Pro**, la última release de cada
uno, todos con identidad `SMK-37 Pro_` comprobada dentro del paquete. De las releases de GitHub de
sus autores y, los ports de genkigenki, de su instalador. Entre ellos OberVave 3.8, Snoop37 (SLOOP),
B3 ORGAN, Frodhes, DUELL, FRASIL, Skiff, SMKSYNTH, Melodee, AMB-1, X0X, fm1-dock 1.1.2 y
`repair-0.1.1` (la reparación de genkigenki). OpenVALive es otro formato (369 KB, sin identidad
legible): se instala con su `FLASH-SMK37.bat`, no lo tocamos.

No están, porque son **solo Elite**: InfeKt, AISLING, OrGigs (su paquete Pro sí está), P-Vox,
Mewcoder, Mini Maestro. **Felucca SMK** no publica paquete: su instalador lo monta con el firmware
016 del propio teclado. **SHRUB** tiene beta para el SMK-37 (<https://shrub.audio/editor/installSMK>),
pero solo publica el paquete Elite (`SHRUB-SMK-Elite.fwsc`); el Pro (`SHRUB-SMK-Pro.fwsc`, identidad
`SMK-37 Pro_901`) todavía no está en su web.

### Probar sin el teclado

El emulador web ya corre el SMK-37 con su panel: <https://joakimeriksson.github.io/fm1-emu/smk37/>
(los ports de genkigenki y el 016 de M-VAVE si le das `SMK-37 Pro_016.fwsc`). Primero ahí.

### Antes de instalar nada en el teclado de verdad

La flash del SMK-37 guarda cosas **únicas de cada unidad** que no se pueden volver a bajar:
la calibración de teclas, pads y ruedas (`trimdat`, en `0xC1000`, el texto en `0xC1224`), el
emparejamiento Bluetooth (`0xC0000`) y la clave del chip (`0xFF000`). Si se pierde la calibración,
se pierde para siempre. Por eso:

1. **Copia completa de la flash, dos veces y comparadas**, por el camino del kit de genkigenki
   (`terceros/smk37/fm1-to-smk37/docs/02-update-and-recovery.md`, sección 3): empezar una
   instalación, mandar `F0 22 24 35 7D F7` al cargador, el chip arranca en su ROM (`WL82 UBOOT1.00`,
   disco USB) y se lee 1 MiB con `jl-uboot-tool`. Comprobar `trimdat` en `0xC1224`.
2. **Vuelta atrás**: M-UPGRADE en la VM con `firmwares/SMK37 PRO/SMK-37 Pro_016.fwsc`. Rescate:
   OCTAVE− al encender.
3. Lo decide Javier, como con el FM-1. Sin copia no se flashea.

### El ATEK303 en el SMK-37: dos caminos

**1. Por fm1-dock (sin compilar nada nuestro).** fm1-dock 1.1.2 publica paquete para el SMK-37
(`fm1-dock-1.1.2-smk37.fwsc`, ya descargado) y su panel le llega a cada módulo como si fuera un
FM-1; lo que el FM-1 no tiene (teclas de fuera, pads, faders, ruedas) le llega como MIDI. Nuestro
`firmwares/propios/dock-animatek/atek303.dock` es del 14/11 (anterior a la 1.6): **sin probar** que
cargue en el dock 1.1.2, y sin pads como pasos.

**2. Port nativo (el bueno).** El ATEK303 está sobre **fm1-base**, y fm1-base ya tiene la placa
SMK-37 en la rama `smk37-inhouse` (clonada en `terceros/smk37/fm1-base-smk37`, d5d27c6 del 29/11):
`board = "smk37"` y `model = "pro"` en `fm1.toml` (o `FM1B_BOARD=smk37 FM1B_MODEL=pro`) y sale
`atek303-smk37.fwsc` con la identidad `SMK-37 Pro_` y la misma app; la build del FM-1 no cambia ni
un byte. El panel del FM-1 se queda igual (las 27 teclas del medio, los 14 botones, K5 = MASTER), y
con `PLAT_SMK37` la app puede usar los 16 pads (`plat_pads`, `plat_pad_rgb`), los faders, las ruedas
y los cuatro botones extra. Para un 303, **los 16 pads como los 16 pasos del patrón** (con su color:
nota, acento, slide, silencio, como la carretera del editor) y los faders para CUTOFF, RESO, ENV MOD y
DECAY. Lo que haría falta:

- Mover el submódulo `atek303/base` de `e07ebca` (main) a `smk37-inhouse` y comprobar que la build
  del FM-1 sale idéntica.
- El mapa de la flash por placa (`APP_STORE_MAP`): los presets y los OPTIONS cambian de sitio.
- Los pads, faders y ruedas, detrás de `PLAT_SMK37`; el simulador ya los tiene (`template/tests/smk37.txt`).
- Estado de esa capa en fm1-base: **«blind»**, escrita del análisis de genkigenki y sin confirmar en
  un teclado. El Pro de Javier sería de los primeros en probarla.

Compilar es ejecutar código de terceros (la imagen de build de fm1-base): lo aprueba Javier.
