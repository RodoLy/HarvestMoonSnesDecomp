# Changelog

*Español abajo.*

## 1.7.2

### In short

- **Endless game**: your husband, or the Goddess, stays home after the ending.
- **A game saved on the last night** keeps your husband, or the Goddess, when you open it again.
- **The ending's last words** go by how much your husband, or the Goddess, loves you.

### Fixed

- **Endless game, married to a suitor or to the Goddess**: the morning after the ending your husband said he was going back to his parents' home and left, and the saved game kept Eve (or Ann) as your wife too. The Goddess was gone from the house until the game was opened again. Now it is a day like any other, and they are at home. A game already saved after that morning stays as it is: go on from a save state, or the other diary, from before the ending.
- **A game saved on the last night** (going to bed on Summer 29, Year 3) and opened again: the ending had Eve (or Ann) in the place of your husband, or of the Goddess, and with *Endless game* she was your wife that morning, and left. Now they are there, also in a game you already saved that night.
- **The ending's last words**: with no child, your husband, or the Goddess, complained that you work too hard however much you were loved: the game went by the love of the girl whose place they have in the ending. Now it goes by their own, as a wife's does, and loving you much they would like a baby.
- **Save states and the Goddess**: after seeing the ending, a save state from before it had the house without her, and one from the middle of it, loaded after opening the game again, showed Eve in her place. She is there now.

## 1.7.1

### In short

- **Dialogues stay in their place** with *Dialogue size*: some came out in the middle of the screen.
- **Remember zoom per place**: the farm, the town, the mountain... each with its own, if you like.

### Remember zoom per place

- **Remember zoom per place** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)): each place outside keeps a zoom of its own, in every season: the farm, the town, the square, the road, the mountain and its summit. It is back whenever you are there. It starts off.
- **Choose them in Options > Screen**, in the launcher and in the game (Esc): with the option on there is a row for each place, and a dot marks where you are. Or change the one you are in with **-** and **+**, or **Ctrl and the mouse's wheel**.
- **A place with none follows *Camera zoom***, so that one still changes them all at once. Indoors, *Indoor zoom* goes on as it was. They are in RecompLauncher too.

### Fixed

- **Dialogues in the middle of the screen** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)): with *Dialogue size* not at 100%, the text boxes that go at the top moved. At 50% they came out in the middle, and at 150% they went off the screen and could not be read. Each one stays next to its own edge now, at any size.

## 1.7.0

### In short

- **Camera zoom**: from 50% to 200%, with the - and + keys or Ctrl and the mouse's wheel.
- **Indoor zoom**: houses and shops can have one of their own.
- **Dialogue size**, apart from the zoom.
- **What each version brought**: this window now goes back through all of them.
- **Reset everything**, in Options > General.

### Camera zoom and the size of the texts

- **Camera zoom** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)): see more of the map on every side (down to 50%, twice as far each way) or see it larger (up to 200%). People, animals and tools keep their proportions, and the view stops at the map's edges. It works with every *Widescreen* shape, ultrawide included.
- **Indoor zoom**: houses, shops, the barn, the coop and the caves can have a zoom of their own. It starts *As outside*, so with *Camera zoom* alone everything goes together.
- **Dialogue size**, apart from the camera: the text boxes stay as they are at any zoom, or take the size you choose (50% to 150%; more than 100% needs a wide picture). Under 100%, the pause menu gets smaller with them.
- **While you play**: the **-** and **+** keys, or **Ctrl and the mouse's wheel**; inside a building with a zoom of its own, they change that one. All three are in Options > Screen, in the launcher and in the game (Esc), change at once, and are in RecompLauncher too.
- **Everything starts at 100%**, which is the game's own picture. Small rooms are centred, and the title, the diaries and the ending keep the original's size.

### What each version brought

- **Every version's news in one window**: the one that opens after an update has the versions before it at the bottom (**< >**, or a click), as far back as the first one. Up and down, or the mouse's wheel, go through the text, which is all there now instead of only its start.
- **Any time**: Options > General > *What each version brought*, in the launcher and in the game (Esc). On Android too, where that window did not open until now.

### Reset everything

- **Reset everything** (Options > General): options, improvements, cheats, keys and gamepad buttons, all as they first were, in the launcher and in the game (Esc). Your language, ROMs, mods, diaries and save states stay, and it asks first. *Default options*, just above it, is still only for the options.

### Removed

- **OPTIONS on the title screen**: the title has the game's own three entries again. The options are still a key away, there and anywhere in the game (Esc, or L3 / Guide).

### Fixed

- **Loading a save state in widescreen**: a person far to one side could show on the other side for an instant.
- **Some characters of the launcher and the pause menu**: the 5 looked like a 9 (50% read as 90%), the 7 like a 1, the Z like a 2, the j had no dot, and the × of *Window size* was broken. They are clear now.

## 1.6.0

### In short

- **The game updates itself**: *Update* in the launcher downloads the new version and opens it.
- **Ultrawide screens**: 21:9 and up to 32:9, with *Widescreen* in Options.
- **The view stops at the map's edges** in widescreen: no more black at the side.
- **The launcher in tabs**: Improvements and Options, by theme.

### The game updates itself

- **Update, and it is done**: when there is a new version, *Update* in the launcher downloads it, puts it in place of the one you have and opens it again, on Windows, Mac and Linux. No page, no unzipping. Your diaries, save states, mods, options and controls stay as they are. (Versions before this one open the page instead: this one is the last to put in by hand.)
- **On Android** it downloads the new version and opens Android's installer, which asks you to confirm (the first time, also to allow this app to install apps).
- **Nothing half done**: the download is checked against the size and SHA-256 GitHub publishes, it can be cancelled, and if anything fails you keep the version you had, and the button opens the page as before.
- **From RecompLauncher**, it is RecompLauncher that updates the game, as always.

### Ultrawide screens

- **Widescreen on ultrawide monitors** ([#8](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/8)): the Widescreen option now fills 21:9 screens (3440×1440, 5120×2160 and the like), up to 32:9, and long phones: over twice the width of the original on the farm, in town and on the mountain, with nothing stretched or cut. The text, the clock and the menus stay in the middle.
- **Choose the shape**: Widescreen, now below Window size in Options (also in the in-game options, Esc, and in RecompLauncher), offers your screen's shape, 16:10, 16:9, 21:9 or 32:9. It changes at once, also while playing, and the window takes that shape. Who had it on keeps the screen's shape.
- **The window never opens larger than the screen**: a size that does not fit is made as large as it can be, in the same shape.
- **The view stops at the map's edges**, on 16:9 and 16:10 too: near an edge, the side that used to turn black now stays full of map. A map narrower than the screen is centred, and small rooms keep their size, in the middle.

### The launcher, tidied up

- **Improvements in four tabs by theme**: General, Farm, Love and family, and Cheats, instead of one long list. Each tab shows whole, with no scrolling.
- **Options in two tabs**: Screen and General. *OPTIONS on the title screen* moved there from Improvements, and *Widescreen* is only there now.
- **The explanations show whole**: the box below grew, so the long ones (the crop bag, the wife's help, the Goddess, the suitors) are no longer cut.
- **RecompLauncher** has the same groups.

### Fixed

- **The ending's credits in widescreen**: a piece of the next page of names showed at the side. They now keep the original's size.

## 1.5.2

### Fixed

- **The men's pictures in the pause menu**: on the Hearts page of the male suitors, each one showed his whole body from the chin down. Each now shows his head and shoulders, as the girls do.

## 1.5.1

### Fodder in the crop bag, stacks and hand feeding

- **Fodder fits in the crop bag** ([#6](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/6)): the fodder you take from the silo's spout goes into the bag with Q like a crop. Taken out (Q with free hands, or chosen in the pause menu), it goes into a trough with A, as the silo's does. The pause menu calls it Fodder.
- **Up to 10 of a kind in each of the bag's 9 places**: what you put in joins a place holding the same thing (up to 10), else takes a new place, so the bag holds up to 90. Taking out takes one at a time. The pause menu shows how many each place holds. The diary keeps the counts in a small file next to it (`<rom>.bag`); a diary without it, or from before, gives one of each. Save states keep them too.
- **Hand feeding** (new option in Improvements, also in the in-game options, Esc, and in RecompLauncher): in the barn, with fodder in your hands, A facing a grown cow and she eats it from your hand: she is fed for the day (the night counts her as fed, as from her trough), and her trough stays empty. A full trough, a cow already fed by hand that day, or a calf: a word, and the fodder stays in your hands. Your wife's help leaves the cows fed by hand alone.
- **Q works on the place you mark**: the place where you leave the pause menu's cursor on the bag's row is marked (a gold border), and Q with free hands takes one out of it. With none marked, the last place, as before.
- **Shipping one place at a time**: holding Q at the shipping box now ships one place of the bag, all it holds (10 turnips, say), and leaves the others as they are: the marked place, or, with none marked, the last place whose item sells (fodder and food with no price are skipped). In the pause menu, X on a place ships that one. Before, it shipped everything, and stopped at the first item the box does not take.
- **Fed today, in the pause menu**: the Animals tab shows which animals have eaten today, fed by hand too: the fodder (or the chicken feed) next to a cow or hen that ate, and "fed today" / "not fed yet" when you choose her. Grown cows in the barn and hens in the coop; calves, chicks and the animals outside (they graze) have no mark.

### Fixed

- **What's new in Spanish**: the box the launcher shows after an update read only the first 16 KB of CHANGELOG.md, so the Spanish notes, in its second half, came out cut short or not at all. It now reads all of it (and a copy with Windows line ends too).

## 1.5.0

### Mods that change the game's code

- **Mods that change the game's code** now work (*Intuitive Ranch Master* and other gameplay or bug-fix patches): each routine whose code a turned-on mod changes runs from the patched ROM in a built-in 65816 interpreter, and the rest of the game stays C. Only with a mod in `mods/` turned on; with no mods, or mods that change only data, nothing changes. The suitors, the Goddess and the other improvements keep working alongside it; with *Intuitive Ranch Master* 2.6.1 so do the crop bag, walking through crops and one seed at a time, done at the same places in its code ([details](docs/MODS.md#what-works)).
- **Each mod says which ROM it is for** (`ROM = USA, Europe, Japan` in its `mod.ini`, USA if it says nothing), in a column of the Mods page; one that is not for the ROM being played is greyed out and not applied. Mods that change the game's code run only on the USA ROM.
- **The Mods page tells what each mod does**: only data or the game's code; for a code mod, which improvements work with it (adapted only to *Intuitive Ranch Master* 2.6.1); and which mods turned on change the same bytes (the last one turned on wins there).

### Recomp Achievements

- **Recomp Achievements**: started from RecompLauncher, the game reports [RecompLauncher's achievements](https://recomplauncher.com/achievements). The library (`third_party/rl_achievements`) reads the console's WRAM once a frame (the SNES addresses `0x00000`-`0x1FFFF`, which is `g_ram` as it is) for the rules of the list written on recomplauncher.com. A diary that loads and a state of the pause menu are reported as loaded saves; the cheats and the save states make the session's unlocks Casual, the improvements and the mods do not. Started on its own, nothing changes. Android asks for the INTERNET permission, for the local connection to RecompLauncher on the phone. The first list, 33 achievements for the USA ROM, is in `achievements/harvestmoon-snes-usa.json`, for RecompLauncher, which hosts the lists; none fires from just loading a diary. The heart event and the wedding are events the port fires, so they also count with the male suitors and the Goddess. `.recomp.json` describes the project for recomp.fyi and other lists.

### RecompLauncher

- **RecompLauncher sets it all up**: `recomplauncher.json` takes the USA, European and Japanese ROMs, and the game's page has every option of `config.ini`: video, sound, language, the improvements (male suitors, the Goddess, the pause menu and its crop bag, longer days...), the cheats and the mods (`[Mods] On = *` turns on every folder in `mods/`, in name order). The diaries and save states go to the game's `saves` folder (`--saves <folder>`), so RecompLauncher can back them up; the first time, the ones next to the ROM are copied there (and left where they were).

### Save states keep the crop bag

- **Save states keep the crop bag** ([#5](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/5)): loading a state puts back what the bag held at that moment, as it does with what lies on the map. Before, the bag kept what went into it after the state was saved, so an egg picked up and put in the bag was on the ground and in the bag at once. States saved with earlier builds still load (they carry no bag, so it stays as it is); states saved now do not load in earlier builds.

### Bokujou Monogatari (Japan)

- **Bokujou Monogatari (Japan)** plays too: the launcher recognises the Japanese cartridge and the game runs on its data, its text and its font (the kana name screen, its dialogues, the diary, the dates). As with the European one, each table is looked up where the Japanese ROM has it (`src/romver_japan.inc`, made by `tools/rom_align.c`, which now also takes by hand the stretches no anchor finds: `--same`).
- What the Japanese version does its own way is in the C too: its RAM (the date's names are shorter, so most variables sit 32 bytes lower; what its data names is translated), the date's and the girl's names, the diary's line, its letters two tiles wide and the diary screens. With the USA and European ROMs nothing changes. Details: [docs/versiones/MAP.md](docs/versiones/MAP.md).
- The improvements speak Japanese with the Japanese ROM: the male suitors, the Goddess and your wife's help have their texts in Japanese (`native/japanese.c`: kana, and the kanji the game's font has), drawn with the game's own letters, 16 pixels wide, and broken into lines the Japanese way (13 letters a line, no line starting with a comma, a full stop or a small kana, a sentence that does not fit going down whole). With the USA and European ROMs they stay in English, as before.
- **Change ROM** in the launcher's menu, at the start and in the game (Esc): the ROMs next to the program (and in `roms/`), or any other file. Each one keeps its own diaries and save states. In the game it asks first, keeps the diaries of the one being played and starts the other from its first screen. Until now the ROM was chosen only the first time.

### Harvest Moon (Europe)

- **Harvest Moon (Europe)** plays too: the launcher recognises the PAL cartridge and the game runs on its data (its title, its diary). The program follows the USA version and looks each of that ROM's tables up where the European one has it (`src/romver.c`, tables made by `tools/rom_align.c`). With the USA ROM nothing changes.
- The improvements work with it too: the male suitors, the Goddess, your wife's help, the mods' tile changes and the pause menu (with the girls' and the suitors' faces) find their scripts, texts and pictures where the European ROM has them.
- Windows: `build.bat` links WinHTTP, which the update check needs (without it the build stopped at the end).

### Male suitors

- **Male suitors** (an improvement, off by default): five men can be courted as the girls are: **Eve's fan** (the Visitor), **a carpenter** (only the one by his house on the mountain), **Ann's father** and **the two shipping workers**.
  - **Hearts and gifts:** talk to one, or hold something in front of him and press A to give it; each has his favourites. He answers in the game's own text box, by how much he likes you. The pause menu's Hearts page shows theirs, with their faces, on Up / Down.
  - **Heart event** at five hearts, in the game's way: someone comes to your farm to ask for help (Eve, his brother, Ann, the other shipper), you find him (the mountain lake, the woods, the graves by the church, the town, the mountain path) and talk to him, as with the girls (walking up is not enough), a choice, and the day ends. The next morning something is left on the farm.
  - **Festivals:** at the Flower and Harvest festivals, once the mayor says to pick a partner, ask him to dance: he dances with you in the couples' dance, in the girl's place.
  - **The Star Night** (winter 24): the day before he says where he will be (the church or the bar); go there and, after the game's own line of his, he has his own for that night, and his love goes up as the girl's of the place does. The men the game brings to its gatherings answer the game's way first, so its scenes (the festivals' marks, the Star Night's end) go on as in the original.
  - **Save states** keep them too: their love, the day's dance and heart event, and a scene going on. Loading a state from before a dance lets you ask him again (before, the dance stayed used for the rest of the day). States saved with earlier builds still load.
  - **Proposal** with the Blue Feather at ten hearts, and **the wedding** a week later: the game's own scene, with him beside you.
  - **Married life:** he keeps the wife's own days, placed by the game's own scripts where and when it places her (he appears in his place, as she does; he only walks when "Your wife helps" has him doing a chore).
  - **Adoption:** when the game would have a child born, two Harvest Sprites knock and come in by the door with the baby, hop to the crib and lay it there, and leave by the door; then you name the baby on the game's names screen, and it is the game's own child.
  - **The ending** with him in the wife's place.
  - Their love, heart events and the wedding are kept in the diary ([the plan](docs/suitors/PLAN.md)).

### The Goddess of Spring

- **The Goddess of Spring** (an improvement, off by default): offerings at her small pond on the mountain raise her hearts (her favourites, the dear things, much more); at ten hearts, with the house built up, a **Golden Feather** (sold for 5,000 G by the Blue Feather's seller, on Sundays in town; held up in gold) **shown at her pond** calls her out of the water, in the game's own scene (the one the axe calls there, with her sparkles instead of the gold axe), and gets a yes (everything she says is in the game's own text box, with its letter sound). **A week later the wedding plays in front of the church** — the game's own wedding scene, with her as the bride (her original sprite) and the **seven Harvest Sprites as the guests**. Married, she is there as herself, **floating** (a goddess does not walk), with a wife's day: at home in the morning, in one place by the table; out on the farm from 9:00, around the barn's door, going out and coming in by the house's door; home again at 18:00, and all day when it rains or snows; at midday she has her own chore, blessing the field with the sparkles of her pond scene. **Talk to her** and she answers in the game's own text box, letter by letter with its sound. With the house at its second extension she can **have children**, by the game's own rules and scenes: she is the wife in bed on the birth's days (with her green hair), and has her own lines while expecting and as a mother. Her family is the **Water Imp**, the spring's spirit (his own sprite from the ROM): he comes to the wedding and to the birth, and in the ending he waits in front of the family's house, as a wife's family does. In the **game's ending** she is the wife who walks with you through the town and on the hill. Her **face from the ROM** and her hearts are in the pause menu's Hearts tab.

## 1.0.0

The first full version: the whole game on its code rewritten in C, on Windows, Mac, Linux and Android.

- **Picture filters** (Options → Filter): scanlines, CRT, and green (four shades, as on the first handheld screens).
- **Smooth pixels** (Options → Picture): a soft, rounded look (Scale2x twice, then a soft scale); it goes with any filter.
- **RecompLauncher**: every download has a `recomplauncher.json`, so [RecompLauncher](https://recomplauncher.com) can install the game, check your ROM and start it, with fullscreen, widescreen, window size, v-sync and sprite flicker on the game's page. The program takes the ROM as `--game <path>` too (as before, a path on its own works the same).
- **Controllers in the launcher**: its bottom line names the connected pad's own buttons for choosing and going back, and the window comes to the front at start, so a pad works right away when another program opens the game.

## 0.2.0-beta

- **Ready-made downloads** for Windows, Mac (Apple Silicon and Intel), Linux and **Android** — no need to build anything.
- **Android** (phones, tablets, AYN Thor): touch controls in the look of the game's menus (in the side bars at 4:3, see-through with widescreen); on two-screen devices like the **AYN Thor**, the pause menu stays **live on the second screen**, used by touch.
- **Mods**: a `mods` folder and a **Mods** page in the launcher; drop the community's IPS / BPS patches in and turn them on. Your ROM is never changed.
- **The launcher by day**: the start screen's farm under a sunny sky.
- New improvements (all off by default):
  - **Your wife helps on the farm**: married with her ten hearts, talk to her again after her line of the day and she offers to help for a day, three days or a week; mornings she feeds the animals and waters (half of the work at most, hopping over fences), then goes to her midday chores. Her question has the game's own text box and letter sound.
  - **Her old clothes some days**: one day in two your wife wears the clothes she wore before the wedding (an improvement of its own).
  - **Crop bag**: 9 slots for what you carry, inside the pause menu; hold Q at the shipping box to ship it all.
  - **Walk through crops**: crops no longer block the way, and the plants sway as you pass.
  - **One seed at a time**: each use sows only the tile in front of you.
  - **Mouse controls**: click to use a tool, walk or talk; the pause menu works with the mouse too.
- **Pause menu** (Harvest Moon 64 style): tools and seeds with their original sprites, an Inventory tab, and an **Animals** tab (cows with ten hearts of happiness, chickens).
- **Widescreen** follows your screen's shape (16:10 or 16:9) and now covers the start screens too (logo, intro, title, diaries).
- Fixes: the intro road no longer goes crooked when Start is pressed; picking up with "walk through crops" no longer harvests endlessly. On Windows, a ROM in a folder with accents or other letters now opens; a ROM still in its .zip / .7z download is recognised and the launcher says to extract it.

## 0.1.0-beta

The first playable beta: the whole game on its code rewritten in C, a
launcher in the look of the game (options, controls, save states; English,
Spanish and Italian), widescreen, the Harvest Moon 64-style pause menu,
OPTIONS on the title screen, the endless game, fast text, longer days, and
cheats. Built on your own computer with `build.bat`.

---

# Cambios

## 1.7.2

### En breve

- **Juego infinito**: tu esposo, o la Diosa, se queda en casa después del final.
- **Una partida guardada la última noche** conserva a tu esposo, o a la Diosa, al volver a abrirla.
- **Las últimas palabras del final** van por cuánto te quiere tu esposo, o la Diosa.

### Arreglos

- **Juego infinito, con un pretendiente o con la Diosa**: la mañana siguiente al final tu esposo decía que se regresaba a casa de sus papás y se iba, y la partida guardada se quedaba también con Eve (o Ann) como esposa. La Diosa no estaba en la casa hasta volver a abrir el juego. Ahora es un día como cualquier otro, y están en casa. Una partida que ya se guardó después de esa mañana se queda como está: sigue desde un estado guardado, o desde el otro diario, de antes del final.
- **Una partida guardada la última noche** (al dormir el 29 de verano del año 3) y vuelta a abrir: en el final salía Eve (o Ann) en el lugar de tu esposo, o de la Diosa, y con *Juego infinito* la esposa de esa mañana era ella, y se iba. Ahora están ahí, también en una partida que ya habías guardado esa noche.
- **Las últimas palabras del final**: sin hijos, tu esposo, o la Diosa, se quejaba de que trabajas demasiado por mucho que te quisiera: el juego iba por el cariño de la chica cuyo lugar ocupan en el final. Ahora va por el suyo, como el de una esposa, y si te quiere mucho le gustaría tener un bebé.
- **Los estados guardados y la Diosa**: después de ver el final, un estado de antes tenía la casa sin ella, y uno de en medio, cargado al volver a abrir el juego, mostraba a Eve en su lugar. Ahora está ahí.

## 1.7.1

### En breve

- **Los diálogos se quedan en su lugar** con el *Tamaño de los diálogos*: algunos salían en medio de la pantalla.
- **Recordar zoom por lugar**: la granja, el pueblo, la montaña... cada uno con el suyo, si quieres.

### Recordar zoom por lugar

- **Recordar zoom por lugar** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)): cada lugar de afuera guarda su propio zoom, en todas las estaciones: la granja, el pueblo, la plaza, el camino, la montaña y la cima. Vuelve cada vez que regresas. Empieza apagado.
- **Se eligen en Opciones > Pantalla**, en el launcher y dentro del juego (Esc): con la opción prendida hay una fila por lugar, y un punto marca dónde estás. O cambias el del lugar donde estás con **-** y **+**, o **Ctrl y la rueda del ratón**.
- **Un lugar sin zoom propio sigue al *Zoom de la cámara***, así que con ese se cambian todos a la vez. Adentro, el *Zoom en interiores* sigue igual. También están en RecompLauncher.

### Arreglos

- **Diálogos en medio de la pantalla** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)): con el *Tamaño de los diálogos* distinto de 100%, los cuadros de texto que van arriba se movían. A 50% salían en medio, y a 150% se salían de la pantalla y no se podían leer. Ahora cada uno se queda junto a su orilla, con cualquier tamaño.

## 1.7.0

### En breve

- **Zoom de la cámara**: de 50% a 200%, con las teclas - y + o Ctrl y la rueda del ratón.
- **Zoom en interiores**: las casas y las tiendas pueden tener el suyo.
- **Tamaño de los diálogos**, aparte del zoom.
- **Novedades de cada versión**: esta ventana ahora recorre todas las anteriores.
- **Restaurar todo**, en Opciones > General.

### Zoom de la cámara y tamaño de los textos

- **Zoom de la cámara** ([#13](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/13)): ve más mapa por los cuatro lados (hasta 50%, el doble de lejos en cada sentido) o velo más grande (hasta 200%). Las personas, los animales y las herramientas guardan sus proporciones, y la vista se detiene en los bordes del mapa. Funciona con todas las formas de *Pantalla ancha*, también las ultra anchas.
- **Zoom en interiores**: las casas, las tiendas, el establo, el gallinero y las cuevas pueden tener su propio zoom. Empieza en *Igual que afuera*, así que con solo el *Zoom de la cámara* cambia todo junto.
- **Tamaño de los diálogos**, aparte de la cámara: los cuadros de texto se quedan igual con cualquier zoom, o del tamaño que elijas (de 50% a 150%; más de 100% necesita una imagen ancha). Con menos de 100%, el menú de pausa se achica con ellos.
- **Mientras juegas**: las teclas **-** y **+**, o **Ctrl y la rueda del ratón**; dentro de un lugar con su propio zoom, cambian ese. Las tres opciones están en Opciones > Pantalla, en el launcher y dentro del juego (Esc), cambian al momento, y también están en RecompLauncher.
- **Todo empieza en 100%**, que es la imagen del juego tal cual. Los cuartos pequeños quedan centrados, y el título, los diarios y el final guardan el tamaño original.

### Novedades de cada versión

- **Las novedades de todas las versiones en una ventana**: la que se abre después de actualizar tiene abajo las versiones anteriores (**< >**, o un clic), hasta la primera. Con arriba y abajo, o la rueda del ratón, recorres el texto, que ahora está completo y no solo el principio.
- **Cuando quieras**: Opciones > General > *Novedades de cada versión*, en el launcher y dentro del juego (Esc). También en Android, donde esa ventana no se abría hasta ahora.

### Restaurar todo

- **Restaurar todo** (Opciones > General): opciones, mejoras, trucos, teclas y botones del mando, todo como al principio, en el launcher y dentro del juego (Esc). Tu idioma, tus ROMs, los mods, los diarios y los estados guardados se quedan, y pregunta antes. *Opciones originales*, justo arriba, sigue siendo solo para las opciones.

### Se quitó

- **OPTIONS en la pantalla de título**: el título vuelve a tener las tres opciones del juego. Las opciones siguen a una tecla, ahí y en cualquier momento del juego (Esc, o L3 / Guía).

### Arreglos

- **Al cargar un estado guardado en pantalla ancha**: una persona lejos, a un lado, podía salir un instante en el lado contrario.
- **Algunas letras del launcher y del menú de pausa**: el 5 parecía un 9 (50% se leía como 90%), el 7 un 1, la Z un 2, la j no tenía punto, y la × de *Tamaño de la ventana* salía rota. Ya se leen bien.

## 1.6.0

### En breve

- **El juego se actualiza solo**: *Actualizar* en el launcher descarga la versión nueva y la abre.
- **Pantallas ultra anchas**: 21:9 y hasta 32:9, con *Pantalla ancha* en Opciones.
- **La vista se detiene en los bordes del mapa** en pantalla ancha: ya no se pone negro un lado.
- **El launcher en pestañas**: Mejoras y Opciones, por tema.

### El juego se actualiza solo

- **Actualizar, y listo**: cuando hay una versión nueva, *Actualizar* en el launcher la descarga, la pone en lugar de la que tienes y la vuelve a abrir, en Windows, Mac y Linux. Sin página y sin descomprimir nada. Tus diarios, estados guardados, mods, opciones y controles se quedan como están. (Las versiones anteriores a esta abren la página: esta es la última que se pone a mano.)
- **En Android** descarga la versión nueva y abre el instalador de Android, que te pide confirmar (la primera vez, también permitir que esta app instale apps).
- **Nada a medias**: la descarga se compara con el tamaño y el SHA-256 que publica GitHub, se puede cancelar, y si algo falla sigues con la versión que tenías y el botón abre la página como antes.
- **Desde RecompLauncher**, es RecompLauncher quien actualiza el juego, como siempre.

### Pantallas ultra anchas

- **Pantalla ancha en monitores ultra anchos** ([#8](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/8)): la opción Pantalla ancha ahora llena las pantallas de 21:9 (3440×1440, 5120×2160 y parecidas), hasta 32:9, y los teléfonos alargados: más del doble del ancho original en la granja, el pueblo y la montaña, sin estirar ni recortar nada. Los textos, el reloj y los menús quedan en el centro.
- **Elige la forma**: Pantalla ancha, ahora debajo de Tamaño de la ventana en Opciones (también en las opciones dentro del juego, Esc, y en RecompLauncher), ofrece la forma de tu pantalla, 16:10, 16:9, 21:9 o 32:9. Cambia al momento, también jugando, y la ventana toma esa forma. Quien ya la tenía encendida sigue con la forma de su pantalla.
- **La ventana ya no se abre más grande que la pantalla**: un tamaño que no cabe queda tan grande como se pueda, con la misma forma.
- **La vista se detiene en los bordes del mapa**, también en 16:9 y 16:10: cerca de un borde, el lado que antes se ponía negro ahora sigue lleno de mapa. Un mapa más angosto que la pantalla queda centrado, y los cuartos pequeños quedan de su tamaño, en el centro.

### El launcher, más ordenado

- **Mejoras en cuatro pestañas por tema**: General, Granja, Amor y familia, y Trucos, en vez de una lista larga. Cada pestaña se ve completa, sin bajar.
- **Opciones en dos pestañas**: Pantalla y General. *OPTIONS en la pantalla de título* pasó ahí desde Mejoras, y *Pantalla ancha* ahora está solo ahí.
- **Las explicaciones se leen completas**: el cuadro de abajo creció, así que las largas (la mochila, la ayuda de tu esposa, la Diosa, los pretendientes) ya no se cortan.
- **RecompLauncher** tiene los mismos grupos.

### Arreglos

- **Los créditos del final en pantalla ancha**: a un lado se asomaba un pedazo de la página siguiente de nombres. Ahora quedan del tamaño original.

## 1.5.2

### Arreglos

- **Las fotos de los hombres en el menú de pausa**: en la página de corazones de los pretendientes, cada uno salía de cuerpo entero desde la barbilla. Ahora sale su cabeza con los hombros, como las chicas.

## 1.5.1

### Forraje en la mochila de cosechas, pilas y comida a mano

- **El forraje cabe en la mochila de cosechas** ([#6](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/6)): el forraje que sacas de la salida del silo entra en la mochila con Q, como una cosecha. Al sacarlo (Q con las manos libres, o eligiéndolo en el menú de pausa) va a un comedero con A, igual que el del silo. El menú de pausa lo llama Forraje.
- **Hasta 10 de una misma cosa en cada uno de los 9 lugares de la mochila**: lo que guardas se suma a un lugar que ya tenga lo mismo (hasta 10), si no ocupa uno nuevo, así que caben hasta 90. Se saca de uno en uno. El menú de pausa muestra cuántos hay en cada lugar. El diario guarda las cantidades en un archivo pequeño a su lado (`<rom>.bag`); un diario sin él, o de antes, da uno de cada cosa. Los estados guardados también las conservan.
- **Comida a mano** (opción nueva en Mejoras, también en las opciones dentro del juego, Esc, y en RecompLauncher): en el establo, con forraje en las manos, A frente a una vaca adulta y lo come de tu mano: queda alimentada por ese día (en la noche cuenta como si hubiera comido de su comedero), y su comedero sigue vacío. Con el comedero lleno, frente a una vaca que ya comió de tu mano ese día o frente a un ternero: un aviso, y el forraje sigue en tus manos. La ayuda de tu esposa no vuelve a alimentar a las vacas que alimentaste a mano.
- **Q trabaja con la casilla que marques**: la casilla donde dejas el cursor del menú de pausa, en la fila de la mochila, queda marcada (con borde dorado), y Q con las manos libres saca uno de ella. Sin ninguna marcada, la última, como antes.
- **Enviar una casilla a la vez**: mantener Q en la caja de envíos ahora manda una casilla de la mochila, toda (por ejemplo 10 nabos), y deja las demás como están: la casilla marcada o, si no hay ninguna, la última cuyo objeto se vende (el forraje y la comida sin precio se saltan). En el menú de pausa, X sobre una casilla manda esa. Antes mandaba todo, y se detenía en el primer objeto que la caja no acepta.
- **Quién ya comió, en el menú de pausa**: la pestaña Animales muestra qué animales ya comieron hoy, también los que alimentaste a mano: el forraje (o el alimento de gallinas) junto a la vaca o gallina que comió, y "ya comió hoy" / "aún sin comer" al elegirla. Vacas adultas en el establo y gallinas en el gallinero; los terneros, los pollitos y los animales afuera (pastan) no llevan marca.

### Arreglos

- **Las novedades en español**: el cuadro que muestra el launcher después de actualizar leía solo los primeros 16 KB de CHANGELOG.md, así que las notas en español, en su segunda mitad, salían cortadas o no salían. Ahora lo lee completo (también una copia con saltos de línea de Windows).

## 1.5.0

### Mods que cambian el código del juego

- **Los mods que cambian el código del juego** ahora funcionan (*Intuitive Ranch Master* y otros parches de jugabilidad o de corrección): cada rutina cuyo código cambia un mod activado corre desde la ROM parchada en un intérprete 65816 integrado, y el resto del juego sigue en C. Solo con un mod en `mods/` activado; sin mods, o con mods que solo cambian datos, nada cambia. Los pretendientes, la Diosa y las demás mejoras siguen funcionando con él; con *Intuitive Ranch Master* 2.6.1 también la mochila de cosechas, caminar entre cultivos y semillas de una en una, que se hacen en los mismos puntos de su código ([detalles](docs/MODS.es.md#qué-funciona)).
- **Cada mod dice para qué ROM es** (`ROM = USA, Europe, Japan` en su `mod.ini`, USA si no lo dice), en una columna de la página de Mods; uno que no es para la ROM con la que juegas aparece atenuado y no se aplica. Los mods que cambian el código del juego solo corren con la ROM USA.
- **La página de Mods dice qué hace cada mod**: solo datos o el código del juego; si es de código, qué mejoras funcionan con él (adaptadas solo a *Intuitive Ranch Master* 2.6.1); y qué mods activados cambian los mismos bytes (ahí gana el último activado).

### Recomp Achievements

- **Recomp Achievements**: abierto desde RecompLauncher, el juego da los [logros de RecompLauncher](https://recomplauncher.com/achievements). La biblioteca (`third_party/rl_achievements`) lee la WRAM de la consola una vez por cuadro (las direcciones de la SNES `0x00000`-`0x1FFFF`, que son `g_ram` tal cual) para las reglas de la lista escrita en recomplauncher.com. Cargar un diario o un estado del menú de pausa se avisa como partida cargada; los trucos y los estados guardados hacen que los logros de la sesión cuenten como Casual, las mejoras y los mods no. Abierto solo, no cambia nada. Android pide el permiso INTERNET, para la conexión local con RecompLauncher en el teléfono. La primera lista, 33 logros para la ROM de USA, está en `achievements/harvestmoon-snes-usa.json`, para RecompLauncher, que aloja las listas; ninguno salta solo por cargar un diario. El evento de corazón y la boda son eventos que lanza el port, así que también cuentan con los pretendientes y la Diosa. `.recomp.json` describe el proyecto para recomp.fyi y otras listas.

### RecompLauncher

- **RecompLauncher lo configura todo**: `recomplauncher.json` acepta las ROMs USA, europea y japonesa, y la página del juego tiene todas las opciones de `config.ini`: video, sonido, idioma, las mejoras (pretendientes hombres, la Diosa, el menú de pausa y su mochila, días más largos...), los trucos y los mods (`[Mods] On = *` activa todas las carpetas de `mods/`, por nombre). Los diarios y estados van a la carpeta `saves` del juego (`--saves <carpeta>`), para que RecompLauncher pueda respaldarlos; la primera vez se copian ahí los que estén junto a la ROM (y se quedan donde estaban).

### Los estados guardados conservan la bolsa

- **Los estados guardados recuerdan la mochila de cosechas** ([#5](https://github.com/RodoLy/HarvestMoonSnesDecomp/issues/5)): al cargar un estado, la mochila vuelve a tener lo que tenía en ese momento, igual que lo que hay en el mapa. Antes conservaba lo que se metió después de guardar el estado, así que un huevo recogido y metido en la mochila quedaba en el suelo y en la mochila a la vez. Los estados guardados con versiones anteriores siguen cargando (no traen la mochila, así que se queda como está); los que se guarden ahora no cargan en versiones anteriores.

### Bokujou Monogatari (Japón)

- **Bokujou Monogatari (Japón)** también se juega: el launcher reconoce el cartucho japonés y el juego corre sobre sus datos, su texto y su fuente (la pantalla de nombres en kana, sus diálogos, el diario, las fechas). Como con la europea, cada tabla se busca donde la tiene la ROM japonesa (`src/romver_japan.inc`, hecha con `tools/rom_align.c`, que ahora también acepta a mano los tramos que ningún ancla encuentra: `--same`).
- Lo que la japonesa hace a su manera también está en el C: su RAM (los nombres de la fecha son más cortos, así que casi todas las variables quedan 32 bytes más abajo; lo que nombran sus datos se traduce), los nombres de la fecha y de la chica, el renglón del diario, sus letras de dos tiles de ancho y las pantallas del diario. Con las ROM de EE. UU. y Europa no cambia nada. Detalles: [docs/versiones/MAPA.es.md](docs/versiones/MAPA.es.md).
- Las mejoras hablan japonés con la ROM japonesa: los pretendientes hombres, la Diosa y la ayuda de tu esposa tienen sus textos en japonés (`native/japanese.c`: kana, y los kanji que trae la fuente del juego), dibujados con las letras del propio juego, de 16 píxeles, y cortados en renglones a la japonesa (13 letras por renglón, ninguno empieza con una coma, un punto ni un kana pequeño, y una frase que no cabe baja entera). Con las ROM de EE. UU. y Europa siguen en inglés, como antes.
- **Cambiar de ROM** en el menú del launcher, al inicio y en pleno juego (Esc): las ROM junto al programa (y en `roms/`), o cualquier otro archivo. Cada una tiene sus propios diarios y estados guardados. En pleno juego pregunta antes, guarda los diarios de la que se está jugando y empieza la otra desde su primera pantalla. Hasta ahora la ROM se elegía solo la primera vez.

### Harvest Moon (Europa)

- **Harvest Moon (Europa)** también se juega: el launcher reconoce el cartucho PAL y el juego corre sobre sus datos (su título, su diario). El programa sigue a la versión de EE. UU. y busca cada tabla de esa ROM donde la tiene la europea (`src/romver.c`, tablas hechas con `tools/rom_align.c`). Con la ROM de EE. UU. no cambia nada.
- Las mejoras también funcionan con ella: los pretendientes hombres, la Diosa, la ayuda de tu esposa, los cambios de tiles de los mods y el menú de pausa (con las caras de las chicas y de los pretendientes) buscan sus guiones, textos y gráficos donde los tiene la ROM europea.
- Windows: `build.bat` enlaza WinHTTP, que necesita la búsqueda de actualizaciones (sin eso la compilación fallaba al final).

### Pretendientes masculinos

- **Pretendientes hombres** (una mejora, apagada de fábrica): cinco hombres se pueden cortejar como a las chicas: **el fan de Eve** (el Visitor), **un carpintero** (solo el que está junto a su casa en la montaña), **el papá de Ann** y **los dos repartidores**.
  - **Corazones y regalos:** háblale a uno, o ponte frente a él con algo en las manos y presiona A para regalárselo; cada uno tiene sus favoritos. Contesta en la caja de texto del propio juego, según cuánto le gustas. En el menú de pausa, la página de Corazones muestra los suyos, con su cara, con Arriba / Abajo.
  - **Evento de corazón** con cinco corazones, como en el juego: alguien llega a tu granja a pedir ayuda (Eve, su hermano, Ann, el otro repartidor), lo encuentras (el lago de la montaña, el bosque, las tumbas junto a la iglesia, el pueblo, el camino de la montaña) y le hablas, como con las chicas (acercarse no basta), una pregunta, y el día termina. A la mañana siguiente hay algo en la granja.
  - **Festivales:** en el de las Flores y el de la Cosecha, cuando el alcalde dice que elijas pareja, invítalo a bailar: baila contigo en el baile de parejas, en el lugar de la chica.
  - **La Noche de Estrellas** (invierno 24): el día anterior te dice dónde va a estar (la iglesia o el bar); ve ahí y, después de su frase del propio juego, tiene la suya para esa noche, y su cariño sube como el de la chica del lugar. Los hombres que el juego lleva a sus reuniones contestan primero como en el juego, así sus escenas (las marcas de los festivales, el fin de la Noche de Estrellas) siguen como en el original.
  - **Estados guardados:** también los guardan a ellos: su cariño, el baile y el evento de corazón del día, y una escena que esté pasando. Al cargar un estado de antes de un baile, puedes volver a invitarlo (antes, el baile quedaba usado el resto del día). Los estados guardados con versiones anteriores siguen cargando.
  - **Propuesta** con la Pluma Azul a los diez corazones, y **la boda** una semana después: la escena del propio juego, con él a tu lado.
  - **Vida de casados:** lleva los mismos días que la esposa, puesto por los propios scripts del juego donde y cuando la pone a ella (aparece en su lugar, como ella; solo camina cuando "Tu esposa ayuda" lo pone a hacer una tarea).
  - **Adopción:** cuando en el juego nacería un hijo, dos Duendes de la Cosecha tocan y entran por la puerta con el bebé, van saltando a la cuna y lo dejan ahí, y salen por la puerta; luego le pones nombre al bebé en la pantalla de nombres del juego, y es el propio hijo del juego.
  - **El final** con él en el lugar de la esposa.
  - Su cariño, sus eventos y la boda se guardan en el diario ([el plan](docs/suitors/PLAN.es.md)).

### La Diosa de la Primavera

- **La Diosa de la Primavera** (una mejora, apagada de fábrica): las ofrendas en su estanque pequeño de la montaña le suben los corazones (sus favoritas, las cosas caras, mucho más); con sus diez corazones y la casa ampliada, una **Golden Feather** (la vende en 5000 G el mismo vendedor de la Blue Feather, los domingos en el pueblo; se levanta en dorado) **mostrada en su estanque** la hace salir del agua, con la escena del propio juego (la que llama el hacha ahí, con sus destellos en lugar del hacha de oro), y consigue un sí (todo lo que dice sale en la caja de texto del propio juego, con su sonido de letras). **Una semana después la boda es frente a la iglesia**: la escena de boda del propio juego, con ella de novia (su sprite original) y los **siete duendes de la cosecha como invitados**. Ya casados, ella está ahí en persona, **flotando** (una diosa no camina), con el día de una esposa: en casa por la mañana, en un solo lugar junto a la mesa; afuera en la granja desde las 9:00, alrededor de la puerta del establo, saliendo y entrando por la puerta de la casa; de vuelta en casa a las 18:00, y todo el día cuando llueve o nieva; a mediodía tiene su propio quehacer, bendecir el campo con los destellos de su escena del estanque. **Háblale** y contesta en la caja de texto del propio juego, letra por letra y con su sonido. Con la casa en su segunda ampliación puede **tener hijos**, con las reglas y escenas del propio juego: en los días del parto ella es la esposa en cama (con su pelo verde), y tiene sus propias frases embarazada y ya de mamá. Su familia es el **Water Imp**, el espíritu del manantial (su propio sprite de la ROM): va a la boda y al parto, y en el final espera frente a la casa de la familia, como la familia de una esposa. En el **final del juego** ella es la esposa que camina contigo por el pueblo y en la colina. **Su cara de la ROM** y sus corazones están en la pestaña Corazones del menú de pausa.

## 1.0.0

La primera versión completa: todo el juego sobre su código reescrito en C, en Windows, Mac, Linux y Android.

- **Filtros de imagen** (Opciones → Filtro): Scanlines (líneas de barrido), CRT y Verde (cuatro tonos, como las primeras pantallas portátiles).
- **Píxeles suaves** (Opciones → Imagen): un aspecto suave y redondeado (Scale2x dos veces y luego un escalado suave); va con cualquier filtro.
- **RecompLauncher**: cada descarga trae un `recomplauncher.json`, para que [RecompLauncher](https://recomplauncher.com) pueda instalar el juego, revisar tu ROM y arrancarlo, con pantalla completa, panorámica, tamaño de ventana, v-sync y parpadeo de sprites en la página del juego. El programa también acepta la ROM como `--game <ruta>` (como antes, la ruta sola funciona igual).
- **Controles en el lanzador**: la línea de abajo dice qué botones del control conectado eligen y regresan, y la ventana se pone al frente al abrir, para que el control funcione de inmediato cuando otro programa abre el juego.

## 0.2.0-beta

- **Descargas listas para jugar** para Windows, Mac (Apple Silicon e Intel), Linux y **Android**: ya no hay que compilar nada.
- **Android** (teléfonos, tablets, AYN Thor): controles táctiles con el aspecto de los menús del juego (en las franjas de los lados en 4:3, transparentes con pantalla ancha); en equipos de dos pantallas como la **AYN Thor**, el menú de pausa queda **en vivo en la segunda pantalla** y se usa tocándolo.
- **Mods**: una carpeta `mods` y una página **Mods** en el launcher; pon ahí los parches IPS / BPS de la comunidad y actívalos. Tu ROM nunca se modifica.
- **El launcher de día**: la granja de la pantalla de inicio bajo un cielo soleado.
- Mejoras nuevas (todas apagadas de fábrica):
  - **Tu esposa te ayuda en la granja**: casado y con sus diez corazones, háblale otra vez después de su frase del día y te ofrece ayudarte un día, tres días o una semana; en las mañanas alimenta a los animales y riega (como máximo la mitad del trabajo, brincando las cercas) y luego se va a sus quehaceres del mediodía.
  - **Su ropa de soltera algunos días**: uno de cada dos días tu esposa se viste con la ropa de antes de la boda (una mejora aparte).
  - **Mochila de cosechas**: 9 espacios para lo que cargas, dentro del menú de pausa; mantén Q en la caja de envíos para enviarlo todo.
  - **Caminar entre cultivos**: los cultivos ya no bloquean el paso y las plantas se mecen al pasar.
  - **Una semilla a la vez**: cada uso siembra solo la casilla de enfrente.
  - **Controles con ratón**: clic para usar una herramienta, caminar o hablar; el menú de pausa también funciona con el ratón.
- **Menú de pausa** (estilo Harvest Moon 64): herramientas y semillas con sus sprites originales, una pestaña de Inventario y una de **Animales** (vacas con diez corazones de felicidad, gallinas).
- **Pantalla ancha** que toma la forma de tu pantalla (16:10 o 16:9) y ahora también en las pantallas de inicio (logo, introducción, título, diarios).
- Arreglos: el camino de la introducción ya no se tuerce al presionar Start; recoger con «caminar entre cultivos» ya no cosecha sin fin. En Windows, una ROM en una carpeta con acentos u otras letras ya abre; una ROM todavía dentro de su .zip / .7z se reconoce y el launcher indica descomprimirla.

## 0.1.0-beta

La primera beta jugable: todo el juego sobre su código reescrito en C, un
launcher con el aspecto del juego (opciones, controles, estados guardados;
inglés, español e italiano), pantalla ancha, el menú de pausa estilo
Harvest Moon 64, OPTIONS en el título, el juego sin fin, texto rápido, días
más largos y trucos. Se compilaba en tu propia computadora con `build.bat`.
