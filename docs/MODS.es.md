# Cómo hacer un mod

*[English](MODS.md)*

La versión nativa carga **mods**: cambios a los dibujos, textos, mapas,
música o tablas del juego, hechos por cualquiera y activados en el
launcher (**Mods**, en su primera página). Tu archivo de ROM nunca se
modifica: los mods que activas se aplican a una copia en memoria al
iniciar el juego (y al **Reiniciar**).

## Qué es un mod

Una carpeta dentro de `mods/`, junto al programa (en Android, en la
carpeta de la app en el almacenamiento compartido,
`Android/data/io.github.rodriloy.harvestmoon/files/mods/`, junto a
`config.ini`):

```
mods/
  Textos en español/
    mod.ini
    espanol.ips
  Ropa de invierno/
    mod.ini
    ropa.bps
```

- **`mod.ini`** (opcional): lo que muestra el launcher.

  ```ini
  [Mod]
  Name = Ropa de invierno
  Author = Tu nombre
  Version = 1.0
  Description = El granjero usa bufanda y abrigo todo el año.
  ROM = USA
  ```

  Sin él, el mod aparece con el nombre de su carpeta. **`ROM`** dice para
  qué versión de la ROM se hicieron los parches: `USA`, `Europe` o `Japan`
  (una o varias, separadas por comas); si no lo dice, `USA`. La página de
  Mods lo muestra en una columna (USA, EUR, JPN), y un mod que no es para la
  ROM con la que juegas aparece atenuado y no se aplica (sus bytes caerían
  en lugares equivocados). Los mods que cambian el código del juego solo
  funcionan con la ROM USA.
- **`*.ips` y `*.bps`**: los parches, que se aplican en el orden de sus
  nombres de archivo. Son los parches de siempre del ROM hacking, así que
  cualquier parche hecho para **Harvest Moon (USA)** se puede usar.

## Cómo hacer el parche

1. Copia tu ROM y modifica la copia con las herramientas de siempre: un
   editor de tiles (YY-CHR, Tile Molester) para los dibujos, un editor
   hexadecimal con la tabla de texto del juego para los textos, un editor
   de mapas...
2. Crea el parche a partir de la ROM original y la modificada con
   [Floating IPS (Flips)](https://github.com/Alcaro/Flips). **BPS** es
   mejor opción (revisa que se aplique a la ROM correcta); **IPS** también
   funciona.
3. Pon el parche y un `mod.ini` en una carpeta, la carpeta en `mods/`, y
   actívalo en el launcher.

Lo único que se comparte es el parche: nunca compartas la ROM.

## Qué funciona

Este programa es el juego reescrito en C: lee los **datos** de la ROM
(gráficos, textos, mapas, paletas, música, tablas del juego), así que un
parche que cambia datos (la mayoría de los hacks de gráficos y textos) se
ve en el juego tal cual.

Los parches que cambian el **código** 65816 del juego (hacks de jugabilidad
como *Intuitive Ranch Master*, parches de corrección) también funcionan: al
aplicar los mods, el programa compara la ROM parchada con la original, y
cada rutina del juego cuyo código cambiaron los mods corre **desde la ROM
parchada**, en un intérprete 65816 integrado, sobre la misma memoria y los
mismos chips que el C. Todo lo demás sigue en C. Esto solo pasa con un mod
en `mods/` que esté activado: sin mods, o con mods que solo cambian datos,
el juego corre solo con su C, exactamente como antes.

Lo que conviene saber:

- **Las mejoras y un mod de código.** Las mejoras (Juego infinito, la mochila
  de cosechas, semillas de una en una, caminar entre cultivos, los
  pretendientes hombres, la Diosa...) están escritas en el C. Donde un mod cambia
  la misma rutina en la que actúa una mejora, corre la versión del mod; con
  los mods conocidos, la mejora se hace en el mismo punto del código del mod,
  así que actúan las dos. Con *Intuitive Ranch Master* 2.6.1 todo sigue
  funcionando: la mochila de cosechas y caminar entre cultivos (al soltar un
  objeto) y semillas de una en una (con sus semillas, que ya no piden volver
  a regar) funcionan junto con él, igual que los pretendientes, la Diosa,
  la ayuda de la esposa, Juego infinito y el menú de pausa (las rutinas que
  el código del mod llama sin haberlas cambiado siguen corriendo en C, con
  sus mejoras). Lo que el propio mod cambia, lo cambia: el año del diario se
  muestra a su manera (1st, 2nd, 3rd, 4th... hasta 9th), y la esposa (o el
  esposo, que sigue los guiones de la esposa) entra por la puerta en lugar
  de estar en dos lugares a la vez. Con otro mod de código que cambie esas
  mismas rutinas, su código corre tal cual y la mejora no actúa ahí.
- **La página de Mods lo dice.** Para cada mod: si cambia solo datos o el
  código del juego; si es de código, qué mejoras funcionan con él (están
  adaptadas solo a *Intuitive Ranch Master* 2.6.1: con otro mod, u otra
  versión, que cambie sus rutinas, la página nombra las que no van a
  funcionar); y cuando dos mods activados cambian los mismos bytes, que ahí
  gana el último activado.
- Con un mod de código el juego sigue a 60 cuadros por segundo: solo crece
  un poco el trabajo de la computadora en cada cuadro, y un cuadro tarda
  bastante menos de un milisegundo de los 16,7 que tiene, así que no se nota.
- Los estados guardados son de los mods con los que se hicieron (como
  antes).

## Detalles

- Los parches IPS son para la ROM **sin** cabecera de copiador (`.sfc`,
  2 MB). Para un parche hecho para una ROM con cabecera (`.smc`), agrega
  `Header = yes` en `mod.ini`.
- Los mods se aplican en el orden en que los activaste. Un parche BPS
  revisa la ROM que recibe: si otro mod cambió la ROM antes, no se aplica
  y el launcher dice por qué. Los IPS se aplican tal cual (si dos cambian
  los mismos bytes, gana el último).
- Un mod que falla se deja fuera; los demás sí se aplican.
- Activar o desactivar mods dentro del juego tiene efecto al
  **Reiniciar** (o la próxima vez que abras el programa). Los estados
  guardados son de los mods con los que se hicieron.
