# Rock Band Unplugged (EUR, ULES01243) — Multijugador para 2 en PPSSPP

> Las dos consolas tienen que llevar **la misma versión**: la 1.1 y la 1.1.1 no se conectan con la 1.0.

Plugin para PPSSPP que añade multijugador (COOP o VERSUS) para dos consolas en la misma red: los dos tocáis **la misma
canción a la vez**, repartiéndoos los 4 instrumentos (de **1 a 3 cada uno**). Lo que hace tu compañero con sus pistas (aciertos,
fallos, energía, pistas despejadas) se ve y se oye en tu pantalla. En COOP la puntuación es de los dos; en VERSUS, cada uno lleva la suya.

## Instalación (en las dos consolas)

1. Cierra PPSSPP.
2. Ejecuta `./instalar.sh` desde esta carpeta (igual en las dos consolas). Copia el plugin a
   `PSP/PLUGINS/rbmulti/` y activa *Habilitar redes/WLAN* en PPSSPP (guarda antes una copia de `ppsspp.ini`).
   **No hace falta ninguna IP ni servidor ad hoc**: las consolas se encuentran solas en la red de casa.
3. Las dos consolas necesitan el mismo juego (EUR) y, para las canciones descargables, el mismo DLC.

## Cómo se juega

1. En el **menú principal** del juego entra en **MULTIJUGADOR**. Uno elige *Crear partida* y el otro *Unirse a una partida*.
2. Cuando os conectéis, el **anfitrión** entra en PARTIDA RÁPIDA y elige canción y dificultad como siempre.
3. Aparece el **reparto de instrumentos** en las dos pantallas: ▲▼ para moverse, ◄► para cambiar de quién es cada
   instrumento (cada uno tiene que llevar entre 1 y 3). El anfitrión pulsa × para empezar.
4. El juego del invitado se coloca solo en la misma canción. Cuando los dos la han cargado hay una cuenta
   atrás y arranca a la vez.
5. Durante la canción solo puedes moverte entre tus instrumentos; el sistema de frases funciona como siempre (cada
   consola decide la cadencia solo con sus pistas: con un instrumento te llegan frases más a menudo que con tres).
   Una etiqueta **P2/P1** en la esquina de abajo te dice hacia qué lado (y a cuántas pistas) está tu compañero.
   **Ayudar al compañero**: **toca SELECT** (pulsar y soltar, con una mano) y se abre un panel unos 3 s con el
   mini-marcador y las acciones; elige con la **cruceta**. Otro toque de SELECT lo cierra. Mientras está
   abierto la cruceta no toca notas; △ ○ × □ siguen funcionando como siempre. Abajo, en la esquina, pone «SELECT · ayuda».
   - **→ — intercambio**: propones cambiar el instrumento en el que estás por el que está tocando él.
     Le sale una tarjeta en su esquina y acepta con SELECT y luego → en 4 s; los iconos se cruzan y cada uno pasa al nuevo.
   - **↓ — dar éxtasis**: le pasas medio medidor de éxtasis (o lo que tengas, si es menos). Una estrella
     vuela de tu medidor al suyo. No se puede mientras tienes el éxtasis activo.
   - **← — ¡éxtasis a la de 3!**: si los dos tenéis al menos medio éxtasis, sale una cuenta atrás 3-2-1 en
     las dos pantallas; al «¡YA!» cada uno pulsa SU éxtasis (el plugin no lo activa por vosotros). Si los activáis a
     menos de 1 s y con el multiplicador al máximo: **doble éxtasis ×20**. Al lado del «¡YA!» se ve quién lo ha activado.
   - **↑ — ¡socorro!**: a tu compañero le sale una tarjeta roja con tu instrumento más apurado y su energía
     (o «¡HA CAÍDO!»), para que te dé éxtasis o te lo cambie.
   - Con el panel abierto también se ve un **mini-marcador**: puntos, % de acierto y racha de cada uno.
   - No mantengas SELECT mientras eliges: en PPSSPP (perfil de Steam Deck) SELECT + ○ hace una captura y
     SELECT + L/R carga/guarda estado. Toca y suelta.
6. **START** pausa a los dos. Desde la pausa cualquiera puede reanudar, abandonar la canción o abrir **CONTROLES** (la
   pantalla del propio juego; solo cambia los tuyos). Mientras uno está en CONTROLES el otro no puede reanudar.
7. Al terminar, pasad las pantallas de resultados y el anfitrión puede elegir otra canción.
8. Para salir del multijugador: SELECT (anfitrión, mientras elige canción) u ○ (invitado, mientras espera).

En CALENTAMIENTO y en NORMAL con «SIN FALLO» no se puede fallar la canción; en NORMAL sin «SIN FALLO» y en SUPERVIVENCIA sí. Los solos los toca el dueño del instrumento (o los dos, con «DUELO DE SOLOS»). Las dos consolas tienen que llevar la misma versión del plugin.

## COOP o VERSUS (lo elige el anfitrión en el reparto, con L y R)

| | COOP | VERSUS |
|---|---|---|
| **Combo, puntos y estrellas** | De los dos: si uno falla, lo perdéis los dos | Cada uno los suyos |
| **Si alguien cae** (sin la casilla SIN FALLO) | Falláis la canción los dos | Quien cae, pierde; el otro sigue tocando |
| **Doble éxtasis ×20** | Sí | No |
| **SELECT** | Ayudas y marcador | Solo el marcador (la cruceta sigue tocando notas) |
| **En la esquina** | «SELECT · ayuda» | Cuántos puntos le sacas (▲) o te saca (▼) |
| **Resumen** | Puntos y estrellas del equipo, y qué % ha puesto cada uno | Quién gana y por qué, y «LA CARRERA» |

En VERSUS no hay SUPERVIVENCIA. Para que los solos sean justos, activad **DUELO DE SOLOS**: los tocáis los dos.

## Opciones del reparto (las elige el anfitrión)

- **DUELO DE SOLOS**: en cada solo tocáis los dos el mismo instrumento y gana el que saque más %.
- **MODO**: NORMAL, CALENTAMIENTO (sin frases) o SUPERVIVENCIA (se puede fallar). En supervivencia el reparto es solo
  el de salida: cada uno puede pasar a **cualquier instrumento que no esté tocando el otro** (por si a uno se le atasca
  la batería, que la coja el otro). Si los dos saltáis a la vez al mismo, se lo queda el anfitrión.
- **SIN FALLO** (casilla debajo de MODO, solo en NORMAL; activada al empezar): desactivada, se juega como el modo
  normal de 1 jugador: una pista sin energía **cae** (se ve tachada en las dos pantallas) y la banda empieza a
  perder; si nadie la rescata en unos segundos, falláis la canción. **Rescate**: activar el éxtasis con al menos medio
  medidor revive todas las pistas caídas (también las del compañero). Si no tiene éxtasis, ¡dáselo con SELECT y luego ↓!
- **CAOS** (NO / SUAVE / LOCO / MAX / PERSONALIZADO): cada cierto tiempo gira una ruleta arriba y sale un efecto
  durante unos segundos: lluvia de puntos ×2, éxtasis gratis, multiplicador ×5, multiplicador congelado, turbo (las
  notas bajan más rápido), niebla, fan pesado (corazones al que va ganando), duelo relámpago (10 s, gana quien acierte
  más notas y se lleva puntos), todo o nada (10 s a ×3, pero si fallas una nota pierdes lo ganado), bola de nieve (con
  ×5, cada frase sube el multiplicador hasta ×8), éxtasis al doble, confeti (no deja ver nada), puntos en negativo (15 s
  en los que todo lo que tocas te RESTA puntos), **radio lejana** (la música suena bajita y con cortes) y **dados**
  (ruedan dos dados en 3D y el multiplicador pasa a valer la suma, de ×2 a ×12, igual para los dos); en LOCO, también
  apagón, **bomba** (pásasela completando una frase antes de que explote, 20 s), **intercambio** de instrumentos y
  **botones del revés** (rojo ↔ azul y amarillo ↔ verde: debajo de la línea de golpeo se ve qué color toca en cada carril).
  **MAX**: sin respiro, efectos más seguidos y los malos y los de duelo salen el triple. **PERSONALIZADO**: con el
  cursor en CAOS, **□** abre la lista de efectos y marcas los que pueden salir (△ todos/ninguno); ritmo de LOCO.
- **SETLIST POR TURNOS**: una canción la elige el anfitrión y la siguiente el invitado (le sale una lista en pantalla).

La barra de éxtasis es de cada uno: solo la llenan tus frases.

**Estrellas de diamante** (solo en COOP y en experto): después de las 5 estrellas y de las doradas, si llegáis a un 5 % más de
puntos que las doradas, las cinco estrellas se vuelven de diamante de golpe. ¡Sorpresa! También salen así en el resumen y, mientras
estéis conectados, en la lista de canciones.

Además, siempre: un destello en tu pista con cada acierto de tu compañero («ecos») y, al acabar cada canción, un
**resumen** con puntos, % de acierto y frases de cada uno, el Rey del caos y el marcador de toda la noche
(se queda hasta que lo cierras con ×).

## Problemas habituales

- **«Activa WLAN…»**: falta el ajuste *Habilitar redes/WLAN* de PPSSPP.
- **«Nadie más en la red de casa»**: las dos consolas tienen que estar en la misma Wi-Fi (la misma red del
  router; una red «de invitados» suele aislar los aparatos entre sí) y con el mismo plugin.
- **«No tienes esta canción»**: al invitado le falta ese DLC.
- El registro del plugin está en `PSP/PLUGINS/rbmulti/log.txt`.

Hecho con ayuda de IA (Claude). El texto del overlay usa Noto Sans Bold (SIL Open Font License).
No incluye ni modifica ficheros del juego.
