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

### New in 1.5.0

- **Male suitors** (an improvement, off by default): five men can be courted as the girls are (Eve's fan, a carpenter, Ann's father and the two shipping workers): hearts and gifts, heart events, festival dances, the Star Night, the Blue Feather, the wedding, married life, adoption by the Harvest Sprites and the ending with him.
- **The Goddess of Spring** (an improvement, off by default): offerings at her pond, a Golden Feather, the wedding in front of the church with the Harvest Sprites as guests, married life floating around the farm, children, and the ending with her.
- **Harvest Moon (Europe) and Bokujou Monogatari (Japan)** play too, with the improvements in Japanese on the Japanese ROM. **Change ROM** in the launcher's menu, at the start and in the game; each ROM keeps its own diaries.
- **Mods that change the game's code** work (*Intuitive Ranch Master* and other gameplay patches), and the Mods page tells what each mod does and which ROM it is for.
- **[Recomp Achievements](https://recomplauncher.com/achievements)** from RecompLauncher, on the USA ROM: 33 achievements, from the first turnip to the golden egg, the wedding and the ending. Cheats and save states make the session's unlocks Casual. They show up once RecompLauncher publishes the list.
- **RecompLauncher** sets it all up: the three ROMs, every option on the game's page, and the diaries and save states in the game's `saves` folder.
- **Save states** keep the crop bag and the suitors' part. The launcher tells you about a new release, and the program has its own icon in Windows.

### Novedades de la 1.5.0

- **Pretendientes masculinos** (una mejora, apagada de inicio): cinco hombres se cortejan como las chicas (el fan de Eve, un carpintero, el papá de Ann y los dos trabajadores del envío): corazones y regalos, eventos de corazón, bailes en los festivales, la Noche de Estrellas, la Pluma Azul, la boda, la vida de casados, la adopción con los Harvest Sprites y el final con él.
- **La Diosa de la Primavera** (una mejora, apagada de inicio): ofrendas en su estanque, una Pluma Dorada, la boda frente a la iglesia con los Harvest Sprites de invitados, la vida de casada flotando por la granja, hijos y el final con ella.
- **Harvest Moon (Europa) y Bokujou Monogatari (Japón)** también se juegan, con las mejoras en japonés en la ROM japonesa. **Cambiar ROM** en el menú del launcher, al inicio y dentro del juego; cada ROM tiene sus propios diarios.
- **Mods que cambian el código del juego** funcionan (*Intuitive Ranch Master* y otros parches de jugabilidad), y la página de Mods dice qué hace cada mod y para qué ROM es.
- **[Logros de Recomp Achievements](https://recomplauncher.com/achievements)** de RecompLauncher, con la ROM de EE. UU.: 33 logros, desde el primer nabo hasta el huevo de oro, la boda y el final. Los trucos y los estados guardados hacen Casual los desbloqueos de la sesión. Aparecerán cuando RecompLauncher publique la lista.
- **RecompLauncher** lo configura todo: las tres ROMs, cada opción en la página del juego, y los diarios y estados guardados en la carpeta `saves` del juego.
- **Los estados guardados** conservan la bolsa de cultivos y lo de los pretendientes. El launcher avisa cuando hay una versión nueva, y el programa tiene su propio icono en Windows.

Everything from 1.0.0 and the betas is still here: see [CHANGELOG.md](https://github.com/RodoLy/HarvestMoonSnesDecomp/blob/main/CHANGELOG.md). / Todo lo de la 1.0.0 y las betas sigue aquí: ver [CHANGELOG.md](https://github.com/RodoLy/HarvestMoonSnesDecomp/blob/main/CHANGELOG.md).

### What's in it / Qué trae
- The whole game in C, with the console's picture and sound. / Todo el juego en C, con la imagen y el sonido de la consola.
- A launcher in the look of the game (English, Español, Italiano): options, controls (keyboard, gamepads, touch), save states. / Un launcher con el aspecto del juego: opciones, controles (teclado, gamepads, táctil), estados guardados.
- **Everything starts off**: the game is exactly the console's until you turn on what you like. / **Todo viene apagado**: el juego es el de la consola hasta que activas lo que quieras.
  - Picture / Imagen: scanlines, CRT, green, smooth pixels.
  - Improvements / Mejoras: widescreen, Harvest Moon 64-style pause menu, crop bag, walk through crops, one seed at a time, mouse controls, male suitors, the Goddess of Spring, your wife helps on the farm, her old clothes some days, fast text, longer days, endless game, OPTIONS on the title screen.
  - Cheats / Trucos: money, stamina, stop the clock, lumber and fodder, seeds and feed, weather.
- **Mods**: drop the community's IPS / BPS patches into `mods/` and turn them on in the launcher (see `mods/MODS.md`). / Pon los parches IPS / BPS de la comunidad en `mods/` y actívalos en el launcher (ver `mods/MODS.es.md`).
- Android: touch controls in the game's style; on two-screen devices (AYN Thor) a live pause menu on the second screen. / Android: controles táctiles con el estilo del juego; en equipos de dos pantallas (AYN Thor), el menú de pausa en vivo en la segunda pantalla.

Found a problem? Please report it in Issues. / ¿Encontraste un problema? Repórtalo en Issues.
