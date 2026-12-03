# Editor de granjeros

*English below.*

Una página para dibujar tu propio granjero sobre los sprites del jugador de
Harvest Moon (SNES). Abre `index.html` con doble clic: funciona en cualquier
navegador, sin internet y sin instalar nada. Los gráficos salen de **tu** ROM;
la página no guarda nada del juego.

1. **Abrir ROM…**: tu copia de Harvest Moon (USA), `.sfc` o `.smc`.
2. **Cabezas**: elige **Cabeza de** una de las chicas del juego (María, Ellen,
   Ann, Nina o Eve), el **Pelo** (rojo, azul marino, negro, dorado, castaño o
   como lo tiene ella) y la **Ropa** (el vestido de Ellen o el overol de
   Jack), y pulsa **Usar**. Su cabeza se pone sobre el cuerpo de Jack con los
   ojos sobre los suyos; una cabeza más ancha que la pieza del juego (16
   píxeles) se estrecha por dentro en vez de cortarse, y el contorno queda
   cerrado. Las tres cabezas (de frente, de espaldas y de lado) se pueden
   retocar píxel a píxel. **Aplicar a todos los cuadros** pone la cabeza donde
   encuentra la de Jack y, en las poses raras, convierte su gorra en pelo.
   Con la ropa de Ellen, quieta y caminando lleva sus piezas tal cual (sus
   sprites están hechos igual que los de Jack); en las demás poses el overol
   toma sus colores: piernas, falda roja, cintura azul y blusa blanca.
3. Retoca los cuadros que quieras: lápiz, goma, cuentagotas y relleno, con
   los 15 colores del jugador (la paleta la comparte con otra gente del juego:
   no hay colores propios). Las piezas se comparten entre cuadros, así que un
   cambio puede verse en varios. **Animación** muestra cualquiera de las 259.
4. **Guardar aspecto**: descarga `<nombre>.png`. Cópialo a la carpeta
   `looks` junto a `HarvestMoonNative.exe`.

Al empezar una partida nueva aparece **Choose Your Farmer** con Jack y cada
aspecto de `looks` (Mejoras → "Elige a tu granjero"). Cada partida guardada
recuerda a su granjero (en `<rom>.player`, junto a la `.srm`).

**Abrir aspecto…** carga un PNG ya hecho para seguir editándolo.

## Sprite editor (English)

Open `index.html` in a browser. Open your ROM, pick one of the girls' heads
(Maria, Ellen, Ann, Nina, Eve), a hair colour none of them has, and Ellen's
dress or Jack's overalls; apply it to every frame, touch up frames, and
**Guardar aspecto** (save look). Put the PNG in `looks/` next to the program: a new game shows it
in **Choose Your Farmer**, and each saved game keeps its farmer.

The look's format is the one `native/player_pack.c` reads: the player's
16x16 pieces (palette 4), 32 to a row, sorted by number, in his colours.
