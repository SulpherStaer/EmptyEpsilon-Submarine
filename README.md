![EmptyEpsilon logo](resources/logo_full.png)

# EmptyEpsilon: submarine version

A bridge simulator in which a crew runs a submarine together. Each player has their own station: one steers, one listens, one fires, and nobody sees everything. A game master (GM) runs the world around them, with enemy subs, sea creatures and walls of rock.

It is based on [EmptyEpsilon](https://github.com/daid/EmptyEpsilon) release EE-2024.12.08, with the spaceship parts taken out. It can't connect to the original game, and scenarios made for the original will often not run.

## Play

Every computer needs the same release of this version, or it can't connect.

1. **Install:** unzip the Windows zip on every computer and start `EmptyEpsilon.exe`. When you update, read `CHANGELOG.md` in the zip first.
2. **Host:** on one computer, choose "Start server" and then a scenario. The others need to reach it on port 35666 (TCP and UDP).
3. **Join:** on the other computers, choose "Start client", pick the server, then your submarine and your station.

| Station | What it does |
|---|---|
| Helms | steers |
| Weapons | loads and fires torpedoes and decoys |
| Engineering | divides power and coolant |
| Sonar | pings, listens and works out what is out there |
| Navigation | keeps the map and the waypoints, and talks to others |

There are also stations that combine these for a small crew, and a main screen for the whole bridge. The GM chooses "Game master" on the computer that hosts.

Settings are in `options.ini` and keys in `keybindings.json`: next to `EmptyEpsilon.exe` on Windows, in `~/.emptyepsilon` on Linux. If something goes wrong on Windows, look in `EmptyEpsilon.log` next to the program.

## Make scenarios

- [submarine/README.md](submarine/README.md): the seabed, the GM's map tools, and an example scenario to start from.
- [submarine/guides/lua-guide.md](submarine/guides/lua-guide.md): how scripts work here, and the traps.
- [submarine/guides/creature-shapes.md](submarine/guides/creature-shapes.md): make or change sea creatures.
- `script_reference.html`: a page with every script function. It is in the zip, and building the game writes it to `../build`. EmptyEpsilon's own website also describes functions that this version doesn't have.

## Build

Put this repository in a folder named `src-EmptyEpsilon`, with [SeriousProton](https://github.com/daid/SeriousProton) (the engine, tag EE-2024.12.08) next to it as `src-SeriousProton`. On Linux:

- `submarine/tools/build.sh` builds the Linux game in `../build`.
- `submarine/tools/build-windows.sh` builds the Windows zip in `../dist`.

[submarine/guides/cpp-guide.md](submarine/guides/cpp-guide.md) lists what to install and the rules for the code. [submarine/README.md](submarine/README.md) lists the test tools.

## Licence and credits

The code is under the GNU General Public License, version 2: see [LICENSE](LICENSE). The fonts and some of the sounds have their own: see [resources/gui/fonts/LICENSE](resources/gui/fonts/LICENSE) and [resources/sfx/customFrontier/License.txt](resources/sfx/customFrontier/License.txt).

EmptyEpsilon is made by Daid and many others; the start screen names them. `CHANGELOG.md` in this folder is EmptyEpsilon's own. The changes in the submarine version are in [submarine/CHANGELOG.md](submarine/CHANGELOG.md).
