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

### New in 1.6.0

- **The game updates itself**: from this version on, *Update* in the launcher downloads the new version, puts it in place and opens it again (on Android, through Android's installer). Your diaries, save states, mods and options stay. This one is the last to put in by hand.
- **Ultrawide screens** ([#8](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/8)): Widescreen fills 21:9 screens, up to 32:9, and long phones, with nothing stretched or cut. Choose the shape in Options: your screen's, 16:10, 16:9, 21:9 or 32:9. It changes at once, also while playing.
- **The view stops at the map's edges**, on 16:9 and 16:10 too: no more black at the side near an edge.
- **The launcher, tidied up**: Improvements in four tabs by theme (General, Farm, Love and family, Cheats) and Options in two, and the explanations show whole.
- **The ending's credits in widescreen** no longer show a piece of the next page of names at the side.

### Novedades de la 1.6.0

- **El juego se actualiza solo**: desde esta versión, *Actualizar* en el launcher descarga la versión nueva, la pone en su lugar y la vuelve a abrir (en Android, con el instalador de Android). Tus diarios, estados guardados, mods y opciones se quedan. Esta es la última que se pone a mano.
- **Pantallas ultra anchas** ([#8](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/8)): Pantalla ancha llena las pantallas de 21:9, hasta 32:9, y los teléfonos alargados, sin estirar ni recortar nada. Elige la forma en Opciones: la de tu pantalla, 16:10, 16:9, 21:9 o 32:9. Cambia al momento, también jugando.
- **La vista se detiene en los bordes del mapa**, también en 16:9 y 16:10: ya no se pone negro el lado cerca de un borde.
- **El launcher, más ordenado**: Mejoras en cuatro pestañas por tema (General, Granja, Amor y familia, Trucos) y Opciones en dos, y las explicaciones se leen completas.
- **Los créditos del final en pantalla ancha** ya no enseñan a un lado un pedazo de la página siguiente de nombres.

Everything from 1.5.2 and before is still here: see [CHANGELOG.md](https://github.com/RodoLy/HarvestMoonSnesDecomp/blob/main/CHANGELOG.md). / Todo lo de la 1.5.2 y anteriores sigue aquí: ver [CHANGELOG.md](https://github.com/RodoLy/HarvestMoonSnesDecomp/blob/main/CHANGELOG.md).

### What's in it / Qué trae
- The whole game in C, with the console's picture and sound. / Todo el juego en C, con la imagen y el sonido de la consola.
- A launcher in the look of the game (English, Español, Italiano): options, controls (keyboard, gamepads, touch), save states. / Un launcher con el aspecto del juego: opciones, controles (teclado, gamepads, táctil), estados guardados.
- **Everything starts off**: the game is exactly the console's until you turn on what you like. / **Todo viene apagado**: el juego es el de la consola hasta que activas lo que quieras.
  - Picture / Imagen: scanlines, CRT, green, smooth pixels.
  - Improvements / Mejoras: widescreen, Harvest Moon 64-style pause menu, crop bag, hand feeding, walk through crops, one seed at a time, mouse controls, male suitors, the Goddess of Spring, your wife helps on the farm, her old clothes some days, fast text, longer days, endless game, OPTIONS on the title screen.
  - Cheats / Trucos: money, stamina, stop the clock, lumber and fodder, seeds and feed, weather.
- **Mods**: drop the community's IPS / BPS patches into `mods/` and turn them on in the launcher (see `mods/MODS.md`). / Pon los parches IPS / BPS de la comunidad en `mods/` y actívalos en el launcher (ver `mods/MODS.es.md`).
- Android: touch controls in the game's style; on two-screen devices (AYN Thor) a live pause menu on the second screen. / Android: controles táctiles con el estilo del juego; en equipos de dos pantallas (AYN Thor), el menú de pausa en vivo en la segunda pantalla.

Found a problem? Please report it in Issues. / ¿Encontraste un problema? Repórtalo en Issues.
