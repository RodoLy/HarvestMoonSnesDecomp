# HarvestMoonSnesDecomp — Harvest Moon (SNES) reescrito en C

[English](README.md) · **Español**

<!-- progress -->
![Reescrito en C: 100.00%](https://img.shields.io/badge/reescrito%20en%20C-100.00%25-2f855a)

**100.00%** del código del juego reescrito en C y verificado: 45176 de 45176 instrucciones, 778 de 778 rutinas (100.0%).
Se calcula con `python3 tools/progress.py --decomp ../HM-Decomp` sobre el desensamblado de HM-Decomp.
<!-- /progress -->
![plataforma: Windows / macOS / Linux / Android](https://img.shields.io/badge/platform-Windows%20x64%20%7C%20Windows%20ARM64%20%7C%20macOS%20%7C%20Linux%20%7C%20Android-blue)
![ROM: no incluida](https://img.shields.io/badge/ROM-no%20incluida-red)

[![Consíguelo en RecompLauncher](https://recomplauncher.com/assets/press/launcher/badge-dark.svg)](https://recomplauncher.com)

Todo el juego reescrito, rutina por rutina, en C que una persona puede leer
y modificar, y **jugable solo sobre ese C**. Cada rutina se comprobó contra
la original byte por byte (toda la memoria, los registros del procesador y
los del DMA deben quedar idénticos). En sentido estricto es una
*reimplementación* en C: el juego se escribió en ensamblador 65816, así que
no había C original que recuperar. Parte del desensamblado de la comunidad
[HM-Decomp](https://github.com/ElisaS-Codes/HM-Decomp) (ElisaS-Codes y
DasK) y viene de
[HarvestMoonSNESRecomp](https://github.com/RodoLy/HarvestMoonSNESRecomp),
la recompilación anterior del juego, ya archivada: este proyecto ocupa su
lugar.

## Jugarlo

> [!IMPORTANT]
> **Necesitas tu propia copia legal de Harvest Moon (USA o Europa) o de Bokujou Monogatari (Japón).** No se incluye
> la ROM ni nada sacado de ella: la primera vez el programa te pide tu
> copia, la revisa y la recuerda (**Cambiar de ROM**, en su menú, juega
> otra). Por favor no pidas ROMs.

**[⬇ Descargar la v1.7.2](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/tag/v1.7.2)** (todas las versiones: [Releases](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases)) · Novedades: [CHANGELOG.md](CHANGELOG.md)

| | Descarga | O compílalo tú |
|---|---|---|
| **Windows** 10/11 | [**HarvestMoon-1.7.2-Windows.zip**](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download/v1.7.2/HarvestMoon-1.7.2-Windows.zip): descomprime y abre `HarvestMoonNative.exe` | `build.bat` |
| **Mac** (macOS 11+) | [**HarvestMoon-1.7.2-Mac.zip**](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download/v1.7.2/HarvestMoon-1.7.2-Mac.zip): descomprime y doble clic en `Harvest Moon.command` | `build_mac.command` |
| **Android** 8+ | [**HarvestMoon-1.7.2-Android.apk**](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download/v1.7.2/HarvestMoon-1.7.2-Android.apk): ábrelo en el equipo para instalarlo | `build_android.bat` (en Windows) |
| **Linux** (x86_64) | [**HarvestMoon-1.7.2-Linux.tar.gz**](https://github.com/RodoLy/HarvestMoonSnesDecomp/releases/download/v1.7.2/HarvestMoon-1.7.2-Linux.tar.gz): descomprime y ejecuta `./HarvestMoonNative` | [ver abajo](#compilar-y-comprobar) |

**O desde [RecompLauncher](https://recomplauncher.com)** (Windows, Mac,
Linux): instala el juego, te pide tu ROM una vez (USA, Europa o Japón), la
revisa y arranca el juego directo. Todas las opciones están también en la
página del juego: video, idioma, las mejoras (pretendientes hombres, la Diosa,
el menú de pausa y su mochila...), los trucos y los mods (todos los de la
carpeta de mods, o ninguno). Guarda tus diarios y estados en la carpeta
`saves` del juego, para poder respaldarlos (la primera vez copia ahí los que
estén junto a tu ROM). El archivo que le dice cómo es
[`recomplauncher.json`](recomplauncher.json), en cada descarga. A mano, el
mismo arranque es `HarvestMoonNative --no-launcher --game "ruta/a/rom.sfc"`
(con `--saves "carpeta"` los diarios van ahí).
Solo con control: **L3** (o Guía) abre el menú del juego, y la línea de
abajo dice qué botones de tu control eligen y regresan.

> [!NOTE]
> **La primera vez tu computadora o teléfono te va a advertir: es normal.**
> Los programas no están firmados con un certificado de pago y el APK no
> viene de la Play Store. Windows: **Más información → Ejecutar de todas
> formas**. Mac: clic derecho → **Abrir**. Android: permite instalar apps
> desde tu navegador o explorador. Las descargas las compila GitHub con
> este código público (pestaña **Actions**) y cada versión trae su SHA-256.

**Versiones nuevas**: el launcher avisa cuando hay una, y *Actualizar* la
descarga, la pone en su lugar y la vuelve a abrir (en Android, con el
instalador de Android). Tus diarios, estados guardados, mods y opciones se
quedan.

**En Android** los controles se dibujan en la pantalla con el aspecto de
los menús del juego (se ocultan cuando usas un mando o los botones del
equipo). En un equipo de dos pantallas como la **AYN Thor**, el menú de
pausa queda en vivo en la pantalla de abajo y se usa tocándolo (abre la
app en la pantalla de arriba).

| Controles táctiles | Las dos pantallas de la AYN Thor |
|---|---|
| ![Controles táctiles](docs/screenshots/android_touch.png) | ![Dos pantallas](docs/screenshots/android_two_screens.png) |

## Qué trae

**Todo viene apagado**, así que el juego es exactamente el de la consola:
activa lo que quieras en el launcher.

### Un launcher con el aspecto del juego

La primera pantalla del programa, dibujada a la resolución del SNES con los
marcos de madera del juego; en el juego se abre con **Esc** (o L3 / Guía) y
el juego queda en pausa. En inglés, español e italiano.

- **Opciones**: pantalla completa, tamaño de ventana, píxeles nítidos o
  exactos, vsync, pantalla ancha, zoom de la cámara (y uno propio para los
  interiores o para cada lugar), tamaño de los diálogos, sprites sin parpadeo, volumen,
  velocidad del avance rápido, idioma.
- **Controles**: **los mandos se configuran solos** (Xbox, PlayStation,
  Switch Pro, 8BitDo… por USB o Bluetooth): conectas uno y juegas. Igual
  puedes cambiar cada botón y cada tecla.
- **Estados guardados**: 10 espacios (F1–F10 cargar, Shift+F1–F10 guardar).
- **Novedades de cada versión**, desde la primera: en Opciones > General, y
  sola después de actualizar.

| Launcher | Opciones | Controles | Mando |
|---|---|---|---|
| ![Launcher](docs/screenshots/launcher.png) | ![Opciones](docs/screenshots/options.png) | ![Controles](docs/screenshots/controls.png) | ![Mando](docs/screenshots/gamepad.png) |

### Pantalla ancha

Más mapa a los lados en vez de franjas negras, con la forma que elijas en
Opciones: la de tu pantalla, 16:10, 16:9 o **ultra ancha** (21:9, como
3440×1440 y 5120×2160, y 32:9), también en las pantallas de inicio. La
vista se detiene en los bordes del mapa y los cuartos pequeños quedan de
su tamaño, en el centro.

| Original (4:3) | Pantalla ancha |
|---|---|
| ![4:3](docs/screenshots/widescreen_off.png) | ![16:9](docs/screenshots/widescreen.png) |

### Zoom de la cámara

Ve más mapa por los cuatro lados, o velo más grande, de 50% a 200%: con las
teclas **-** y **+**, con **Ctrl y la rueda del ratón** o en Opciones. Los
cuadros de texto y los menús tienen su propio tamaño, así que se leen igual
con cualquier zoom.

El zoom es el mismo en todas partes, a menos que les pongas uno propio a las
casas, las tiendas, el establo y las cuevas con **Zoom en interiores**: por
ejemplo, toda la granja afuera y un cuarto que llene la pantalla adentro.

Con **Recordar zoom por lugar**, cada lugar de afuera guarda también el suyo:
la granja a 50% y el camino, que es pequeño, a 125%, por ejemplo. Elígelos en
Opciones, o cámbialo con las mismas teclas cuando estés ahí, y vuelve cada vez
que regreses, en todas las estaciones.

| 100% | 50% |
|---|---|
| ![100%](docs/screenshots/zoom_100.png) | ![50%](docs/screenshots/zoom_50.png) |

### Menú de pausa estilo Harvest Moon 64 *(M o R3)*

Fecha, dinero y energía; tus herramientas y la bodega; los corazones de
cada chica; el estado de la granja; y cada vaca y gallina con su propio
sprite, corazones y cuidados del día. Todas las imágenes son las del
juego, leídas de tu ROM.

| Inventario | Corazones | Granja | Animales |
|---|---|---|---|
| ![Inventario](docs/screenshots/pause_tools.png) | ![Corazones](docs/screenshots/pause_hearts.png) | ![Granja](docs/screenshots/pause_farm.png) | ![Animales](docs/screenshots/pause_animals.png) |

### Nuevo: pretendientes hombres

Cinco hombres se pueden enamorar como las chicas (una mejora, apagada de
fábrica): **el fan de Eve**, **un carpintero**, **el papá de Ann** y **los
dos trabajadores de envíos**. Cada uno tiene sus regalos favoritos, frases
en la caja de texto del juego, corazones en el menú de pausa, un **evento de
corazón** a los cinco corazones, baile en los festivales de las Flores y de
la Cosecha y su propia frase en la Noche de las Estrellas. Con diez
corazones, la Blue Feather lleva a **la boda** (la escena del propio juego);
ya casados, él vive el día de la esposa en la casa y en la granja, y con
"Tu esposa te ayuda" hace sus quehaceres. Los hijos llegan por **adopción**:
dos Duendes de la Cosecha traen al bebé a la cuna. También está en **el
final**. Todo se guarda en el diario ([detalles](CHANGELOG.md),
[el plan](docs/suitors/PLAN.es.md)).

| La boda | En casa |
|---|---|
| ![La boda](docs/screenshots/suitors_wedding.png) | ![En casa](docs/screenshots/suitors_home.png) |

### Nuevo: la Diosa de la Primavera

Las ofrendas en su estanque de la montaña le suben los corazones (una
mejora, apagada de fábrica). Con diez corazones, una **Golden Feather**
mostrada en su estanque la hace salir del agua; una semana después **la
boda** es frente a la iglesia, con los siete Duendes de la Cosecha de
invitados. Ya casados, ella flota por el día de la esposa, bendice el campo
a mediodía, conversa contigo, puede tener **hijos** y camina contigo en
**el final**. Su cara y sus corazones están en el menú de pausa
([detalles](CHANGELOG.md)).

| Sus corazones | La boda | En casa | Conversando | Un hijo | El final |
|---|---|---|---|---|---|
| ![Corazones](docs/screenshots/goddess_hearts.png) | ![Boda](docs/screenshots/goddess_wedding.png) | ![Casa](docs/screenshots/goddess_home.png) | ![Conversando](docs/screenshots/goddess_talk.png) | ![Hijo](docs/screenshots/goddess_child.png) | ![Final](docs/screenshots/goddess_ending.png) |

### Más mejoras

- **Mochila de cosechas** (con el menú de pausa): Q guarda lo que cargas,
  también el forraje del silo: 9 casillas de hasta 10 de una misma cosa, y
  saca de la casilla que marques en el menú de pausa; mantenida en la caja
  de envíos, envía esa casilla entera.
- **Comida a mano**: en el establo, A con forraje en las manos frente a una
  vaca adulta, y lo come de tu mano (alimentada ese día, sin llenar su comedero).
- **Tu esposa te ayuda**: casado y con sus diez corazones, te ofrece ayuda
  por un día, tres o una semana; en las mañanas alimenta a los animales y
  riega (la mitad del trabajo como máximo, cada planta lo mismo que tú).
- **Su ropa de soltera algunos días**: uno de cada dos días se viste con la
  ropa de antes de la boda.
- **Caminar entre cultivos** (se mecen al pasar) y **una semilla a la vez**.
- **Controles con ratón**: clic para usar una herramienta, caminar o hablar.
- **Juego sin fin**, **texto rápido**, **días más largos**, **avance
  rápido** (Tab) y **trucos**.

| Mochila de cosechas | Tu esposa ofrece ayudarte | Su ropa de soltera |
|---|---|---|
| ![Mochila de cosechas](docs/screenshots/crop_bag.png) | ![Tu esposa te ayuda](docs/screenshots/wife_help.png) | ![Su ropa de soltera](docs/screenshots/wife_clothes.png) |

| Mejoras | Trucos |
|---|---|
| ![Mejoras](docs/screenshots/improvements.png) | ![Trucos](docs/screenshots/cheats.png) |

*(Las capturas muestran los menús en inglés; el idioma se cambia en Options → Language.)*

### Mods de la comunidad

Nuevas imágenes, textos, mapas o música como parches IPS / BPS, en una
carpeta dentro de `mods/`; la página **Mods** del launcher activa o apaga
cada uno. Tu ROM nunca se modifica. Cómo hacer uno:
[docs/MODS.es.md](docs/MODS.es.md).

**Nuevo: también funcionan los mods que cambian el código del juego**, como
*Intuitive Ranch Master*: las rutinas que cambia un mod corren desde la ROM
parchada en un intérprete 65816 integrado y el resto sigue en C. Solo con la
ROM USA y un mod activado; sin él, el juego es el C de siempre. Las mejoras siguen
funcionando con él: las que viven en las rutinas que un mod cambia (la
mochila de cosechas, caminar entre cultivos y una semilla a la vez) están
**adaptadas solo a Intuitive Ranch Master 2.6.1**. La página de Mods dice,
para cada mod, si cambia solo datos o el código, qué mejoras funcionan con
él y cuándo dos mods activados cambian los mismos bytes (ahí gana el último
activado). Una **columna ROM** muestra para qué versión es cada mod (USA,
EUR, JPN; `ROM =` en su `mod.ini`, USA si no lo dice): uno que no es para
la ROM con la que juegas aparece atenuado y no se aplica.

| La página de Mods | Un mod de código |
|---|---|
| ![La página de Mods](docs/screenshots/mods.png) | ![Un mod de código](docs/screenshots/mods_code.png) |

### Logros

Abierto desde [RecompLauncher](https://recomplauncher.com), el juego gana
[Recomp Achievements](https://recomplauncher.com/achievements): el launcher
muestra cada logro al desbloquearlo y guarda tus puntos y tu puesto en las
clasificaciones. Los logros son reglas sobre la memoria del juego, escritas
en recomplauncher.com, así que llegan logros nuevos sin actualizar el juego.
Los trucos (dinero, energía, reloj parado, leña y pasto llenos, bolsas llenas,
clima elegido) y cargar un estado guardado hacen que los logros de esa
partida cuenten como *Casual* en vez de *Ranked*; las mejoras, los mods y el
avance rápido no. Abierto solo, el juego hace lo de siempre.

### Teclas

| Tecla | SNES / acción |
|---|---|
| Flechas · X Z S A · C V | Cruceta · A B X Y · L R |
| Enter · Shift derecho | Start · Select |
| Esc · M · Tab (mantenida) | Launcher · menú de pausa · avance rápido |
| F1…F10 · Shift+F1…F10 · F11 | Cargar · guardar un estado · pantalla completa |

## El código

Las 778 rutinas del juego están en `src/`, un archivo por sistema (el
clima, la granja, los animales, los eventos, los menús…), con nombres que
se leen: `src/hm_vars.h` nombra una sola vez cada variable que comparten
los archivos, con una nota de para qué sirve, y `src/hm_regs.h` los
registros de la consola. **[GUIDE.es.md](GUIDE.es.md)** explica cómo
funciona el juego por dentro, para quien no sabe nada de esto, con todo lo
descubierto en el camino (las probabilidades del clima, los errores del
juego original…). En inglés: [GUIDE.md](GUIDE.md).

- `src/` — las rutinas, y el comprobador que las compara con las
  originales (`hm_decomp.c`).
- `native/` — la versión jugable: la ventana, el sonido y los controles
  (`main.c`), el launcher, las mejoras, y los chips de imagen y sonido de
  la consola (`native/chips/`, de snesrecomp, sin cambios).
- `tools/`, `scripts/` — las pruebas y sus recorridos.
- `DECOMPILATION.md` (el método) y `STATUS.md` (notas).

### Compilar y comprobar

```
cmake -S native -B build/native && cmake --build build/native
build/native/HarvestMoonNative /ruta/a/tu/rom.sfc
```

Para Windows desde Linux agrega `-DCMAKE_TOOLCHAIN_FILE=native/mingw-w64.cmake`.
Para comparar las rutinas con las originales, con
[HarvestMoonSNESRecomp](https://github.com/RodoLy/HarvestMoonSNESRecomp)
y HM-Decomp junto a esta carpeta:

```
tools/build.sh --rom /ruta/a/tu/rom.sfc
HM_ROM=/ruta/a/tu/rom.sfc tools/check.sh 2000 10
```

## Por qué existe

Harvest Moon es uno de mis juegos favoritos. Después de la recompilación
quise ir más lejos: entender el juego rutina por rutina y que se jugara
solo sobre ese código.

**Este proyecto se hizo con ayuda de IA.** Yo lo dirigí y supervisé cada
paso: qué hacer, cómo debía comportarse, probarlo en mi propia PC y decidir
qué se queda. Si no te gusta que se haya hecho con ayuda de IA, está bien:
simplemente no lo uses.

## Aviso legal

Este repositorio y sus versiones **no contienen la ROM ni nada generado a
partir de ella** (ni código, gráficos, textos o música del juego): los
programas leen tu copia al iniciar. Necesitas tu propia copia legal de
*Harvest Moon (USA)*, SHA-256
`73a3aa87ddd5ce5df5ba51292316f42b6e128280179b0a1b11b4dcddc17d4163`, de
*Harvest Moon (Europe)*, SHA-256
`8132c05907286564bff12906df6f30c2dc6166c7e3f2a6dcafadef8aa29106df`, o de
*Bokujou Monogatari (Japan)*, SHA-256
`c6f59a195737ff5c5eaa15a9f38e8ec38dcb9f6b62a649a93ac4e0d14ba90392`
(ver [docs/versiones/MAPA.es.md](docs/versiones/MAPA.es.md)).

## Licencia

[PolyForm Noncommercial 1.0.0](LICENSE), la misma que HarvestMoonSNESRecomp:
libre para uso no comercial. Cubre solo el código de este repositorio, no
el juego ni sus datos.

## Créditos

- [HM-Decomp](https://github.com/ElisaS-Codes/HM-Decomp) de ElisaS-Codes y
  DasK: el desensamblado, los nombres y el mapa de la RAM.
- [snesrecomp](https://github.com/RetroPortingToolKit/snesrecomp)
  (RetroPortingToolKit / Matthew Stanley): el recompilador sobre el que
  corre el comprobador, y los chips de imagen y sonido (`native/chips/`,
  con sus licencias).
- [HarvestMoonSNESRecomp](https://github.com/RodoLy/HarvestMoonSNESRecomp):
  las mejoras, el menú de pausa y el mapa de la RAM `hm_ram.h`.
- [SDL3](https://libsdl.org): ventana, sonido y mandos.
- [Recomp Achievements](https://github.com/elripalda/RecompAchievements)
  (RecompLauncher, con rcheevos y cJSON, MIT): los logros
  (`third_party/rl_achievements/`, con su licencia).
- [Pixelify Sans](https://github.com/eifetx/Pixelify-Sans) y
  [Tiny5](https://github.com/Gissio/font_tiny5) (SIL OFL): la letra de los
  menús. Los íconos y la granja del launcher se dibujaron para este proyecto.
- **Harvest Moon** © 1996 Pack-In-Video / AMCCUS, © 1997 Natsume. Todos los
  nombres, personajes y gráficos son de sus dueños; este es un proyecto de
  fans sin fines de lucro, sin relación ni aval de ellos.
