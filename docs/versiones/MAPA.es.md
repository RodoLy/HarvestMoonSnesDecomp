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
| Bokujou Monogatari (J) (V1.0) | medida, no se juega: falta su sistema de texto (ver abajo) |

Ninguna ROM ni pedazo de ella está en el repo: solo direcciones.

## Cómo funciona (`src/romver.c`)

- `hm_rom_select` mira la suma de verificación de la cabecera de la ROM
  cargada (`$FFDC-$FFDF`, la misma en toda copia buena) y elige la versión.
- `hm_rom_at(dirección de USA)` da la dirección de lo mismo en la ROM
  cargada; `hm_rom_usa` hace lo contrario. Con la ROM de USA (o con algo que
  no es ROM) devuelven la dirección tal cual.
- Por versión hay dos tablas, `src/romver_europe.inc`, hechas con
  `tools/rom_align.c`: desde qué byte cambia la distancia, y cuánto (290 y
  284 entradas).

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
   de cada mapa", `maptiles.c`): el C reconoce la rutina por su dirección de
   USA, así que el valor leído pasa por `hm_rom_usa`.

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
rom_align usa.sfc otra.sfc mapa.txt [--trace lecturas.bin informe.txt] [--addrs lista.txt]
          [--sites lugares.txt informe.txt] [--translate lugares.txt salida.txt] [--c-table salida.inc nombre]
          [--code primera última [m8] [x8]]
```

- `rom_align` toma como anclas las secuencias de 12 bytes que están una sola
  vez en cada ROM y crece cada coincidencia byte a byte. Cada byte de la ROM
  de USA queda **igual** (en la misma dirección o en otra), **mismo lugar,
  otros bytes**, o **sin lugar** (ahí se agregó o se quitó algo). Un tramo
  corto con otra distancia que sus dos vecinos, cuando ellos coinciden, es
  una coincidencia por azar (valores repetidos) y toma la de ellos.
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

El mismo método da la mayor parte del camino, pero además le falta:

- su **texto**: otra codificación (kana), otra fuente, otro largo de renglón,
  dakuten, y la pantalla de nombres en kana;
- ocho constantes **sin lugar**, casi todas de texto: los nombres de
  estaciones, días y sufijos (`calendar.c`), los renglones del diario
  (`video.c`) y la tabla de textos (`$83:9BF6`);
- que el launcher la acepte (su título está en kana);
- su **RAM**: `rom_align --code` sobre los bancos de código (`$80`-`$84`)
  muestra 1 875 instrucciones con otra dirección de RAM. 1 816 son variables
  corridas `$20` hacia abajo, casi todas entre `$08D5` y `$09B6` (el mapa al
  que se va, `$098B` en la de USA, es `$096B` en la japonesa); el resto son
  datos leídos como código. El C es coherente con la RAM de USA, pero los
  datos de la ROM japonesa que nombran una variable (guiones de eventos,
  tablas) apuntarían a otra: habría que traducirlos también. La europea
  tiene la misma RAM que la de USA.

Un experimento (las tablas de la japonesa agregadas a `romver.c`) pasa el logo
de Pack-In-Video, la intro y el título; en el título el logo está en la capa
que el juego desliza para las nubes, y la pantalla de diarios sale rota.
