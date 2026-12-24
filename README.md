# 🎮 RBU Multiplayer

**English** · [Español](README.es.md)

**Two-player multiplayer and a practice mode for *Rock Band Unplugged* (PSP, European version ULES01243), on PPSSPP.**

Two people play the same song together, each on their own console with their own instruments. The consoles find each other
over your home Wi-Fi, with no IP addresses to type in. This repository holds the **source code** of the `rbmulti` plugin.

**Just want to play?** Get it ready to use, with an installer and support for custom songs, from
**[RBU Custom Songs](https://github.com/mabifield/rbu-custom-songs)**. The instructions are there too. The in-game screens
are in Spanish for now.

| Choose a game | Split the instruments |
|---|---|
| ![Main menu](docs/img/menu.jpg) | ![Instrument split](docs/img/reparto.jpg) |
| **Help each other mid-song** | **Pause for both players** |
| ![Help panel](docs/img/ayuda.jpg) | ![Pause menu](docs/img/pausa.jpg) |
| **Keep the songs you received** | **Practise a section** |
| ![Received songs](docs/img/recibidas.jpg) | ![Practice mode](docs/img/practica.jpg) |
| **End of a COOP song** | **End of a VERSUS song** |
| ![End of COOP](docs/img/final-coop.jpg) | ![End of VERSUS](docs/img/final-versus.jpg) |

## Features

- **COOP:** synchronised song, with shared score, multiplier and stars, and a summary of what each player contributed.
- **VERSUS:** each player has their own score, multiplier and stars. If one fails, the other keeps playing and wins. An animated ending says who won and why.
- **Diamond stars:** in co-op on Expert, beat the gold stars by 5 %. They use the game's own star, also in the song list.
- **Song transfer:** if the other player is missing a custom song, it's sent automatically (needs the `rbcustoms` plugin).
- **Modes:** normal, warm-up, survival, solo duel, chaos and taking turns to pick songs.
- **Helping each other:** swap instruments, give overdrive, activate it together and call for help.
- **Practice mode:** after failing a song in single player, loop the section you choose.

The full manual is in [`dist/rbmulti/LEEME.md`](dist/rbmulti/LEEME.md) (in Spanish).

## Development

| Path | Contents |
|---|---|
| `plugin/src/mp.c` | Multiplayer logic |
| `plugin/src/native_menu.inc`, `practice.inc` | The in-game menu and practice mode |
| `plugin/src/hooks.c`, `net.c`, `custom.c`, `ui.c` | Game hooks, networking, song transfer and drawing |
| `dist/rbmulti/` | The compiled plugin |

You need [pspdev](https://github.com/pspdev/pspdev) to build it: `tools/build.sh` uses its container through podman, and
`tools/build_win.sh` uses WSL. The result goes to `dist/rbmulti/`.

## Licence

[MIT](LICENSE). The on-screen text uses Noto Sans, which keeps its own licence (SIL Open Font License).

## Disclaimer

A fan project, not affiliated with Harmonix, MTV Games, Electronic Arts, Sony or PPSSPP. It neither includes nor modifies
game files. Made with the help of AI (Claude).
