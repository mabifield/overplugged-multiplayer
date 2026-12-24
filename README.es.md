# 🎮 RBU Multiplayer

[English](README.md) · **Español**

**Multijugador para dos y modo práctica para *Rock Band Unplugged* (PSP, versión europea ULES01243), en PPSSPP.**

Dos personas tocan la misma canción a la vez, cada una en su consola y con sus instrumentos. Las consolas se encuentran
solas en la Wi-Fi de casa, sin escribir ninguna IP. Aquí está el **código** del plugin `rbmulti`.

**¿Solo quieres jugar?** Descárgalo ya preparado, con instalador y con soporte para canciones propias, en
**[RBU Custom Songs](https://github.com/mabifield/rbu-custom-songs)**. Allí están también las instrucciones.

| Elegir partida | Repartirse los instrumentos |
|---|---|
| ![Menú principal](docs/img/menu.jpg) | ![Reparto](docs/img/reparto.jpg) |
| **Ayudarse en plena canción** | **Pausa para los dos** |
| ![Ayuda](docs/img/ayuda.jpg) | ![Pausa](docs/img/pausa.jpg) |
| **Quedarse las canciones recibidas** | **Practicar un trozo** |
| ![Canciones recibidas](docs/img/recibidas.jpg) | ![Práctica](docs/img/practica.jpg) |
| **Final de COOP** | **Final de VERSUS** |
| ![Final de COOP](docs/img/final-coop.jpg) | ![Final de VERSUS](docs/img/final-versus.jpg) |

## Qué hace

- **COOP:** canción sincronizada, con puntuación, multiplicador y estrellas compartidos, y lo que ha aportado cada uno.
- **VERSUS:** cada uno con su puntuación, su multiplicador y sus estrellas. Si uno cae, el otro sigue y gana. Al final, una animación dice quién gana y por qué.
- **Estrellas de diamante:** en COOP y Experto, pasando un 5 % de las doradas. Son las del propio juego, también en la lista.
- **Envío de canciones:** si al otro le falta una custom, se le pasa sola (junto con el plugin `rbcustoms`).
- **Modos:** normal, calentamiento, supervivencia, duelo de solos, caos y setlist por turnos.
- **Ayuda entre jugadores:** cambiar de instrumento, dar éxtasis, activarlo a la vez y pedir socorro.
- **Modo práctica:** al fallar una canción jugando solo, repite en bucle el tramo que elijas.

El manual completo está en [`dist/rbmulti/LEEME.md`](dist/rbmulti/LEEME.md).

## Para desarrollar

| Ruta | Contenido |
|---|---|
| `plugin/src/mp.c` | La lógica del multijugador |
| `plugin/src/native_menu.inc`, `practice.inc` | El menú dentro del juego y el modo práctica |
| `plugin/src/hooks.c`, `net.c`, `custom.c`, `ui.c` | Enganches al juego, red, envío de canciones y dibujo |
| `dist/rbmulti/` | El plugin compilado |

Para compilar hace falta [pspdev](https://github.com/pspdev/pspdev): `tools/build.sh` usa su contenedor con podman y
`tools/build_win.sh` usa WSL. El resultado queda en `dist/rbmulti/`.

## Licencia

[MIT](LICENSE). El texto en pantalla usa Noto Sans, que conserva su propia licencia (SIL Open Font License).

## Aviso

Proyecto de aficionados, sin relación con Harmonix, MTV Games, Electronic Arts, Sony ni PPSSPP. No incluye ni modifica
archivos del juego. Hecho con ayuda de IA (Claude).
