**Harvest Moon (SNES) running on its code rewritten in C**, ready to play on Windows, Mac, Linux and Android (the AYN Thor's two screens included). / **Harvest Moon (SNES) corriendo sobre su código reescrito en C**, listo para jugar en Windows, Mac, Linux y Android (con las dos pantallas de la AYN Thor).

> [!IMPORTANT]
> **You need your own legal copy of Harvest Moon (USA or Europe) or Bokujou Monogatari (Japan).** These downloads have no ROM and nothing taken from it: the first time, the program asks for your copy, checks it and remembers it. / **Necesitas tu propia copia legal de Harvest Moon (EE. UU. o Europa) o Bokujou Monogatari (Japón).** Las descargas no traen la ROM ni nada sacado de ella: la primera vez el programa te pide tu copia, la revisa y la recuerda.

### Downloads / Descargas

| | |
|---|---|
| **Windows** 10/11 (x64) | `HarvestMoon-{VERSION}-Windows.zip`: unzip, open `HarvestMoonNative.exe` / descomprime y abre `HarvestMoonNative.exe` |
| **Mac** (Apple Silicon and Intel, macOS 11+) | `HarvestMoon-{VERSION}-Mac.zip`: unzip, double-click `Harvest Moon.command` / descomprime y doble clic en `Harvest Moon.command` |
| **Android** 8+ (phones, tablets, AYN Thor) | `HarvestMoon-{VERSION}-Android.apk`: open it on the device to install it / ábrelo en el equipo para instalarlo |
| **Linux** (x86_64) | `HarvestMoon-{VERSION}-Linux.tar.gz`: unpack, run `./HarvestMoonNative` / descomprime y ejecuta `./HarvestMoonNative` |

> [!WARNING]
> **Your computer or phone will warn you the first time: that is expected.** This is a free hobby project, not a company's app: the programs are not signed with a paid certificate (Windows, Mac) and the APK is not from the Play Store, so the system cannot vouch for them and asks you first. Nothing is wrong with them: they are built by GitHub itself from the public source in this repository (see the **Actions** tab), and each file's SHA-256 is below so you can check it is the same one. / **Tu computadora o teléfono te va a advertir la primera vez: es normal.** Es un proyecto gratuito hecho por aficionados, no una app de una empresa: los programas no están firmados con un certificado de pago (Windows, Mac) y el APK no viene de la Play Store, así que el sistema no puede responder por ellos y te pregunta antes. No tienen nada malo: los compila GitHub mismo con el código público de este repositorio (ver la pestaña **Actions**), y abajo está el SHA-256 de cada archivo para comprobar que es el mismo.

**What you will see, and what to do / Qué vas a ver y qué hacer:**
- **Windows** — *"Windows protected your PC"*: click **More info → Run anyway**. Your browser may also say the file *"isn't commonly downloaded"*: choose **Keep**. / *«Windows protegió tu PC»*: da clic en **Más información → Ejecutar de todas formas**. El navegador también puede decir que el archivo *«no se descarga habitualmente»*: elige **Conservar**.
- **Mac** — *"cannot be opened because it is from an unidentified developer"*: right-click `Harvest Moon.command` → **Open** → **Open** (on macOS 15: System Settings → Privacy & Security → **Open Anyway**; or, in Terminal, `xattr -dr com.apple.quarantine` on the folder). / *«no se puede abrir porque es de un desarrollador no identificado»*: clic derecho en `Harvest Moon.command` → **Abrir** → **Abrir** (en macOS 15: Ajustes del Sistema → Privacidad y seguridad → **Abrir igualmente**; o, en Terminal, `xattr -dr com.apple.quarantine` sobre la carpeta).
- **Android** — *"For your security, your phone is not allowed to install unknown apps from this source"*: tap **Settings** and allow it for that browser or file manager, then go back and **Install**. Play Protect may offer to scan it: let it, then **Install anyway** if it asks. On the AYN Thor, launch the app on the top screen: the pause menu stays on the lower one. / *«Por tu seguridad, tu teléfono no puede instalar apps desconocidas de esta fuente»*: toca **Ajustes** y permítelo para ese navegador o explorador, luego regresa e **Instalar**. Play Protect puede ofrecer analizarla: déjalo, y si pregunta, **Instalar de todas formas**. En la AYN Thor, abre la app en la pantalla de arriba: el menú de pausa se queda en la de abajo.
- **Linux** — if it does not start, make it executable: `chmod +x HarvestMoonNative`. / si no arranca, hazlo ejecutable: `chmod +x HarvestMoonNative`.

Prefer not to run a downloaded program? Build it yourself from the source with `build.bat` (Windows: no warning then, it is made on your PC), `build_mac.command` or `build_android.bat`. / ¿Prefieres no abrir un programa descargado? Compílalo tú con `build.bat` (en Windows así no sale el aviso, porque se hace en tu PC), `build_mac.command` o `build_android.bat`.

### New in 1.7.2

- **Fixed: the endless game with a husband or the Goddess.** The morning after the ending your husband left for his parents' home, and the saved game kept Eve (or Ann) as your wife too; the Goddess was gone from the house. Now they are at home, on a day like any other. If you play with *Endless game* and are married to one of them, update before the ending: a game already saved after it stays as it is.
- **Fixed: a game saved on the last night.** Opened again, the ending had Eve (or Ann) in the place of your husband, or of the Goddess. Now they are there, also in a game you already saved that night.
- **Fixed: the ending's last words.** With no child, your husband or the Goddess always complained that you work too hard. Now it goes by how much you are loved, as with a wife.
- **Fixed: save states and the Goddess.** After seeing the ending, a save state from before it had the house without her.

### Novedades de la 1.7.2

- **Arreglo: el juego infinito con esposo o con la Diosa.** La mañana siguiente al final tu esposo se iba a casa de sus papás, y la partida guardada se quedaba también con Eve (o Ann) como esposa; la Diosa no estaba en la casa. Ahora están en casa, en un día como cualquier otro. Si juegas con *Juego infinito* y te casaste con uno de ellos, actualiza antes del final: una partida que ya se guardó después se queda como está.
- **Arreglo: una partida guardada la última noche.** Al volver a abrirla, en el final salía Eve (o Ann) en el lugar de tu esposo, o de la Diosa. Ahora están ahí, también en una partida que ya habías guardado esa noche.
- **Arreglo: las últimas palabras del final.** Sin hijos, tu esposo o la Diosa siempre se quejaba de que trabajas demasiado. Ahora va por cuánto te quiere, como con una esposa.
- **Arreglo: los estados guardados y la Diosa.** Después de ver el final, un estado de antes tenía la casa sin ella.

### New in 1.7.1

- **Fixed: dialogues in the middle of the screen** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)). With *Dialogue size* not at 100%, the text boxes that go at the top moved, and at 150% they could not be read. Each one stays in its place now.
- **Remember zoom per place** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)) (Options > Screen), off at first: the farm, the town, the square, the road, the mountain and its summit can each keep a zoom of their own. Choose them in the menu, or with **-** and **+** while you are there. A place with none follows *Camera zoom*.

### Novedades de la 1.7.1

- **Arreglo: diálogos en medio de la pantalla** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)). Con el *Tamaño de los diálogos* distinto de 100%, los cuadros de texto que van arriba se movían, y a 150% no se podían leer. Ahora cada uno se queda en su lugar.
- **Recordar zoom por lugar** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)) (Opciones > Pantalla), apagado al principio: la granja, el pueblo, la plaza, el camino, la montaña y la cima pueden guardar cada uno su propio zoom. Se eligen en el menú, o con **-** y **+** cuando estás ahí. Un lugar sin zoom propio sigue al *Zoom de la cámara*.

### New in 1.7.0

- **Camera zoom** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)): see more of the map on every side, or see it larger, from 50% to 200%, with every *Widescreen* shape. While you play: the **-** and **+** keys, or **Ctrl and the mouse's wheel**; it is in Options > Screen too.
- **Indoor zoom**: houses, shops, the barn, the coop and the caves can have a zoom of their own. It starts *As outside*, so *Camera zoom* alone changes everything.
- **Dialogue size**, apart from the zoom: from 50% to 150%. Under 100%, the pause menu gets smaller with the text boxes.
- **What each version brought** (Options > General): the news window goes back through every version, with the whole text. On Android too.
- **Reset everything** (Options > General): options, improvements, cheats and controls as they first were. It asks first, and your diaries, save states, ROMs and mods stay.
- **Fixed**: loading a save state in widescreen could show a person on the wrong side for an instant; and some characters of the menus were easy to mistake (5 for 9, 7 for 1).
- **Removed**: OPTIONS on the title screen. The options are still on Esc (L3 / Guide), there too.

### Novedades de la 1.7.0

- **Zoom de la cámara** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)): ve más mapa por los cuatro lados, o velo más grande, de 50% a 200%, con todas las formas de *Pantalla ancha*. Mientras juegas: las teclas **-** y **+**, o **Ctrl y la rueda del ratón**; también está en Opciones > Pantalla.
- **Zoom en interiores**: las casas, las tiendas, el establo, el gallinero y las cuevas pueden tener su propio zoom. Empieza en *Igual que afuera*, así que con solo el *Zoom de la cámara* cambia todo.
- **Tamaño de los diálogos**, aparte del zoom: de 50% a 150%. Con menos de 100%, el menú de pausa se achica junto con los cuadros de texto.
- **Novedades de cada versión** (Opciones > General): la ventana de novedades recorre todas las versiones, con el texto completo. También en Android.
- **Restaurar todo** (Opciones > General): opciones, mejoras, trucos y controles como al principio. Pregunta antes, y tus diarios, estados guardados, ROMs y mods se quedan.
- **Arreglos**: al cargar un estado en pantalla ancha, una persona podía salir un instante en el lado contrario; y algunas letras de los menús se confundían (el 5 con un 9, el 7 con un 1).
- **Se quitó** OPTIONS de la pantalla de título. Las opciones siguen en Esc (L3 / Guía), también ahí.

Everything from 1.6.0 and before is still here: see [CHANGELOG.md](https://github.com/RodoLy/HarvestMoonSnesDecomp/blob/main/CHANGELOG.md). / Todo lo de la 1.6.0 y anteriores sigue aquí: ver [CHANGELOG.md](https://github.com/RodoLy/HarvestMoonSnesDecomp/blob/main/CHANGELOG.md).

### What's in it / Qué trae
- The whole game in C, with the console's picture and sound. / Todo el juego en C, con la imagen y el sonido de la consola.
- A launcher in the look of the game (English, Español, Italiano): options, controls (keyboard, gamepads, touch), save states. / Un launcher con el aspecto del juego: opciones, controles (teclado, gamepads, táctil), estados guardados.
- **Everything starts off**: the game is exactly the console's until you turn on what you like. / **Todo viene apagado**: el juego es el de la consola hasta que activas lo que quieras.
  - Picture / Imagen: camera zoom, dialogue size, scanlines, CRT, green, smooth pixels.
  - Improvements / Mejoras: widescreen, Harvest Moon 64-style pause menu, crop bag, hand feeding, walk through crops, one seed at a time, mouse controls, male suitors, the Goddess of Spring, your wife helps on the farm, her old clothes some days, fast text, longer days, endless game.
  - Cheats / Trucos: money, stamina, stop the clock, lumber and fodder, seeds and feed, weather.
- **Mods**: drop the community's IPS / BPS patches into `mods/` and turn them on in the launcher (see `mods/MODS.md`). / Pon los parches IPS / BPS de la comunidad en `mods/` y actívalos en el launcher (ver `mods/MODS.es.md`).
- Android: touch controls in the game's style; on two-screen devices (AYN Thor) a live pause menu on the second screen. / Android: controles táctiles con el estilo del juego; en equipos de dos pantallas (AYN Thor), el menú de pausa en vivo en la segunda pantalla.

Found a problem? Please report it in Issues. / ¿Encontraste un problema? Repórtalo en Issues.
