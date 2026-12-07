# Otras versiones de la ROM

*(English: [MAP.md](MAP.md))*

La versión nativa sigue a **Harvest Moon (USA)**: cada rutina en C hace lo
mismo que la de esa ROM y lee sus datos (gráficos, tablas, texto) en las
direcciones de esa ROM. Con otra versión del cartucho, los mismos datos
están en parte en otro lugar. Aquí está cómo se encuentra cada uno, y lo que
ya se juega.

| Versión | Estado |
|---|---|
| Harvest Moon (USA) | la de referencia |
| **Harvest Moon (Europe)**, PAL | **se juega**: el launcher la reconoce y el juego corre sobre sus datos |
| **Bokujou Monogatari (J) (V1.0)** | **se juega**: el launcher la reconoce y el juego corre sobre sus datos, su texto y su RAM (ver abajo) |

Ninguna ROM ni pedazo de ella está en el repo: solo direcciones.

**Cambiar de ROM**, en el menú del launcher, pasa de una a otra, también en
pleno juego: el juego empieza de nuevo con la otra ROM, como tras un RESET.
Pasar de la ROM USA a la japonesa, y de la japonesa a la europea, da los
mismos cuadros y la misma WRAM que reiniciar con esa ROM (390 cuadros cada
una).

## Cómo funciona (`src/romver.c`)

- `hm_rom_select` mira la suma de verificación de la cabecera de la ROM
  cargada (`$FFDC-$FFDF`, la misma en toda copia buena) y elige la versión.
- `hm_rom_at(dirección de USA)` da la dirección de lo mismo en la ROM
  cargada; `hm_rom_usa` hace lo contrario. Con la ROM de USA (o con algo que
  no es ROM) devuelven la dirección tal cual.
- Por versión hay dos tablas hechas con `tools/rom_align.c`: desde qué byte
  cambia la distancia, y cuánto (`src/romver_europe.inc`, 290 y 284
  entradas; `src/romver_japan.inc`, 63 y 60).

Solo se traduce lo que el C toma **de su propio código**; un puntero leído
de la ROM ya apunta dentro de la ROM cargada. Eso deja cuatro casos:

1. **Constantes de 24 bits** (`#define TABLA 0x81A2AD`): ahora
   `HM_ROM(0x81A2AD)` (en `src/*.c` y `hm_vars.h`).
2. **Direccionamiento absoluto con el banco de datos**: los ayudantes
   `db()` / `db_addr()` / `abs_()` de cada archivo llaman a `hm_rom_at`
   (lo que no es ROM pasa igual, así que sirven también para escribir).
3. **Punteros que el C escribe en la página directa** (dirección de 16 bits
   + banco): la grilla de nombres (`menus.c`), las listas de los estantes
   (`maptiles.c`), los ciclos de color (`intro.c`, `transition.c`,
   `coloranim.c`), la flecha del texto (`text.c`), los gráficos de tiles
   (`mapedit.c`) y las copias por DMA (`intro.c`, `names.c`).
4. **Direcciones de rutinas leídas de la ROM** (`MAP_ROUTINES`, "la rutina
   de cada mapa", `maptiles.c`; los ciclos de colores de cada mapa,
   `coloranim.c`): el C reconoce la rutina por su dirección de USA, así que
   el valor leído pasa por `hm_rom_usa`.

Lo nativo que lee la ROM por su cuenta también traduce: el menú de pausa
(`pause.c`: estantes, precios, caras de las chicas y de los pretendientes),
`mods.c` (los cambios de tiles, sus gráficos, la tabla de figuras), la fuente
del cuadro de texto del programa (`gamefont.c`), la ayuda de la esposa
(`wife.c`: sus guiones y tablas de animación), los pretendientes
(`suitors.c`) y la Diosa (`goddess.c`). Estos dos, además de leer datos (la
tabla de ventas, colores, gráficos), reconocen guiones del juego por su
dirección (el carpintero, la boda, las chispas del estanque): la dirección
que está en la casilla del evento pasa por `hm_rom_usa`; y la de un guion
que ponen en una casilla (la vendedora de plumas, la Diosa en casa), por
`hm_rom_at`. Para lo que se nombra por su lugar en el archivo de la ROM está
`hm_rom_file` (`hm_decomp.h`).

## Cómo se comprobó

- **Con la ROM de USA nada cambia:** los cuatro guiones de `scripts/` y tres
  partidas de prueba con las mejoras activadas, contra `main` sin cambios
  (ya con los pretendientes y la Diosa): los 5 025 volcados (pantalla, RAM y
  VRAM cada 30 cuadros) y las partidas guardadas, idénticos byte a byte.
- **Con la europea, cuadro por cuadro contra USA:** el mismo guion con las
  dos ROMs y una captura cada 30 cuadros: demo, partida nueva, acciones,
  noches, tres partidas de prueba y nueve escenarios más (los cuatro
  festivales, el pueblo, el cruce, el final, la casa de casados y un evento
  de corazón): 5 185 cuadros. Lo único distinto es contenido propio de la
  europea:
  - el título: sus gráficos (la línea del copyright sin la de Natsume,
    "LICENSED TO");
  - el diario: el día sin "th" (la europea corre dos recuadros para taparlo);
  - el objeto `$0B` no hace el sonido `$19` al fallar;
  - textos que la europea corrige o reescribe ("anything" entero donde la de
    USA corta "a / nything", "weathercock", otra frase de la abuela).

  Los tres primeros se confirmaron poniendo en una copia de la ROM de USA el
  dato europeo: con eso las dos quedan iguales.
- **Los pretendientes y la Diosa** (mejoras activadas), también cuadro por
  cuadro y con capturas mientras su cuadro de texto está abierto: hablar
  con el carpintero y regalarle algo, la boda con él, el evento de corazón
  del papá de Ann, el bebé que llega estando casado con él, la boda con la
  Diosa, la Diosa casada (en casa, en la granja y bendiciendo el campo con
  sus chispas) y la vendedora de la Pluma Dorada. Iguales con las dos ROMs,
  y también lo que dicen y lo que suman (textos, cariño, banderas). Sin
  estas traducciones, la europea mostraba letras rotas en ese cuadro de
  texto y el regalo al carpintero sumaba 4 en vez de 20.
- **El menú de pausa** (sus páginas, también la de los pretendientes con sus
  caras, en modo sin pantalla): igual con las dos.

Lo que esto no cubre: lo que los guiones no recorren (la mayoría de los
diálogos), la escena del estanque de la Diosa (ninguna partida de prueba lo
tiene abierto), el baile y la Noche de Estrellas con un pretendiente, y el
final con uno de ellos o con la Diosa. La europea es PAL, pero aquí se juega
a 60 cuadros por segundo, con los tiempos de la de USA.

## Las herramientas

```
build\tools\llvm-mingw-...\bin\x86_64-w64-mingw32-clang.exe -O2 -o rom_align.exe tools\rom_align.c
rom_align usa.sfc otra.sfc mapa.txt [--same primera-última=otra]... [--trace lecturas.bin informe.txt]
          [--addrs lista.txt] [--sites lugares.txt informe.txt] [--translate lugares.txt salida.txt]
          [--c-table salida.inc nombre] [--code primera última [m8] [x8]]
```

- `rom_align` toma como anclas las secuencias de 12 bytes que están una sola
  vez en cada ROM y crece cada coincidencia byte a byte. Cada byte de la ROM
  de USA queda **igual** (en la misma dirección o en otra), **mismo lugar,
  otros bytes**, o **sin lugar** (ahí se agregó o se quitó algo). Un tramo
  corto con otra distancia que sus dos vecinos, cuando ellos coinciden, es
  una coincidencia por azar (valores repetidos) y toma la de ellos.
- `--same` da a mano un tramo que ningún ancla encuentra (direcciones de USA
  primera-última, y dónde tiene la otra ROM la primera): lo mismo a esa
  distancia, como cuando cada entrada de una tabla apunta a otro lugar.
- `tools/rom_trace.ps1` compila aparte una versión de medición (no toca
  `HarvestMoonNative.exe`) que anota cada byte de ROM que lee el juego y cada
  uno que leen los chips por DMA, y la corre con `scripts/` y las partidas de
  prueba.
- `--sites` usa una medición por línea del código (qué línea leyó qué byte):
  así se encontraron las lecturas que faltaba traducir.
- `--code` desensambla el código de USA en ese tramo (por ejemplo `$80:8000
  $84:FFFF`) y muestra cada instrucción que no es lo mismo en la otra ROM
  (otra instrucción, otro valor, una dirección que no apunta a lo mismo).

Generados aquí: `lecturas_*.txt` (lo que lee el juego, por banco, y los
tramos leídos que no son iguales) y `constantes_*.txt` (las 101 direcciones
de ROM que el código nombra, y dónde está cada una en la otra versión). El
mapa completo de cada versión lo escribe `rom_align` en `mapa.txt` (no está
en el repo: pesa 200 KB y sale en menos de un segundo).

| | Japonesa | Europea |
|---|---|---|
| ROM entera, igual | 83,8 % | 97,0 % |
| Bytes que lee el juego, iguales (en algún lugar) | 87,3 % | 92,2 % |
| Bytes que leen los chips (DMA), iguales | 97,8 % | 100 % |
| Constantes del código: iguales / otros bytes / sin lugar | 84 / 4 / 8 | 92 / 4 / 0 |

## La japonesa

Se juega: el launcher la reconoce (su propio título está en kana, así que
muestra "BOKUJOU MONOGATARI") y el juego corre sobre sus datos, su texto y su
fuente: la pantalla de nombres en kana, sus diálogos, el diario y las fechas.
Sus textos, letras y cuadrícula de nombres se leen de la ROM japonesa como
todo lo demás. Además de las tablas, le hizo falta:

- **Dos tramos que ningún ancla encuentra**, dados a mano a `rom_align`
  (`--same`): los punteros de los textos (`$83:9BF6` en la ROM de USA,
  `$83:9B9C` en la japonesa: su tabla de nombres, justo antes, es más corta,
  61 entradas contra 82, y cada puntero es distinto) y el primer ciclo de
  colores del menú del título.
- **Su RAM.** Los nombres de la fecha ocupan 20 bytes (`$08A1-$08B4`) donde
  los de USA ocupan 52 (`$08A1-$08D4`), así que lo que sigue, hasta las
  copias de los registros de pantalla (`$08D5-$19EA` en la de USA), queda
  `$20` más abajo. El C mantiene la RAM de USA; una dirección que nombran los
  datos de la ROM japonesa (el operando de un guion de eventos, las tablas
  de números y nombres del texto) pasa antes por `hm_ram_usa`
  (`hm_decomp.h`). La europea tiene la misma RAM que la de USA.
- **Lo que su código hace a su manera.** Los bancos `$80`-`$84` comparados
  instrucción por instrucción, con el corrimiento de la RAM y las
  direcciones de ROM igualados: todo lo demás es el mismo código. Cada uno
  de estos tiene su rama japonesa en el C:
  - `LoadDateNames` (`calendar.c`): un código para la estación (`$08B1`) y
    uno para el día de la semana (`$08B3`), sin sufijo;
  - `FindMostLovedName` (`people.c`): el nombre de la chica en 4 códigos,
    tomados de los operandos de su propia rutina;
  - `DrawSaveFileLine` (`video.c`): el renglón del diario, 「1年目春の月 3日」;
  - las letras (`text.c`): de dos tiles de ancho (los dígitos y el código
    `$270`, de uno), y la marca de espera en la VRAM `$5520`;
  - las pantallas del diario (`intro.c`): con una partida guardada, BG1 pasa
    a x = `$100` (la otra mitad de su dibujo).

  Lo demás son las escrituras del reset al hardware y dos instrucciones de
  `PrintTextFrame` en otro orden (con el mismo resultado).

Cómo se revisó, con capturas: el título, la intro, una partida nueva (la
pantalla de nombres, los diálogos, el repartidor), el guion `nights` (diez
noches forzadas hasta Año Nuevo), el guion `actions` (herramientas y
botones: el mismo recorrido que con la ROM de USA, a lo sumo un píxel de
diferencia; el cuadro de la fecha 「春の月 1日月曜日」), una noche que escribe
el diario y esa partida cargada de nuevo (「ああああ 1年目夏の月10日」, y la
misma fecha en la RAM), y una partida de prueba de USA cargada (su nombre
sale en kana, como debe). Con las ROM de USA y europea no cambia nada:
`scripts/` y las partidas de prueba, contra la versión anterior, byte a byte.

**Partidas guardadas:** la versión nativa guarda su propia RAM, que mantiene
el orden de USA. Sus partidas japonesas se vuelven a cargar; una partida de
un cartucho o emulador japonés (con la RAM japonesa) lo más probable es que
no (no se probó).

**Las mejoras hablan japonés.** El juego no tiene textos para los
pretendientes hombres, la Diosa ni la ayuda de tu esposa, y su fuente
japonesa no tiene minúsculas, así que con esta ROM dicen sus frases en
japonés: `native/japanese.c` le da a cada texto en inglés su japonés (349),
en kana y con los kanji que trae la fuente (una palabra cuyos kanji no trae
va en kana). `gamefont.c` los dibuja con las letras de la propia fuente, de
16 x 16 (su tabla de grupos en `$83:98A8`), y `textbox_wrap` (`textbox.c`)
los corta en los renglones del cuadro: 13 letras por renglón, entre dos
letras cualesquiera, pero ningún renglón empieza con 、。！？ー… ni con un
kana pequeño; una frase nueva empieza en un renglón nuevo salvo que quepa en
lo que queda, y una que pasaría al renglón siguiente baja entera desde un 、
cuando se puede. Las opciones quedan como las del juego (la primera en la
segunda columna, dos columnas entre cada una). Con las ROM de USA y europea
los textos siguen en inglés y no cambia nada.

Cómo se revisó, con capturas: los escenarios de las mejoras con la ROM
japonesa (una charla y un regalo al carpintero, la Golden Feather comprada
en el pueblo, un evento de corazón, las bodas, la Diosa casada, los duendes
trayendo un bebé), cada página que abren; y cada texto japonés contra su inglés (están todos), la
fuente (cada letra está en ella) y el cuadro (cada uno cabe, con los
renglones cortados como se dijo). Con las ROM de USA y europea los mismos
escenarios dan las mismas imágenes y partidas que antes, byte a byte.

Sin cubrir: los guiones no llegan a la mayoría de los diálogos y eventos. El
japonés de las mejoras es una traducción hecha para este port, no del
juego, y los textos que los escenarios no abren se revisaron solo con el
script.
