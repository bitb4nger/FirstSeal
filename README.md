# The First Seal

*A Wellspring legend* — a Dragon Warrior / Final Fantasy style party RPG for the Arduboy FX-C, set a thousand years before Wellspring.

**Status:** demo v0.1. It covers Brookhollow, the Hollow Cave, Fordmere and the Sunken Crypt, with two bosses and about 45–75 minutes of play.

## Party
| | Class | Battle skill |
|---|---|---|
| Kael | Fighter | GUARD: shields the most-hurt ally |
| Wren | Thief | STEAL (joins in the Hollow Cave) |
| Tova | Mage | FLARE, SPARKS |
| Teo | Healer | MEND, WARD, MEND ALL |

## Controls
D-pad moves. A talks, opens and confirms. B opens the menu (ITEM / SPELL / STATUS / SAVE) and cancels. You can save anywhere.

## Layout
- `FirstSeal.ino`: Arduboy hardware layer (display, FX chip, save, sound)
- `game.cpp`: the whole game (field, scripts, menus, shops, inns, battles)
- `platform.h`: the interface shared by the Arduboy build and the desktop harness
- `tools/content.py`: maps, story scripts, enemies, items, shops, spells and the XP curve
- `tools/art.py`: tiles, sprites, enemy art and title (drawn in code)
- `tools/build.py`: packs content into `fxdata/` and generates `data_ids.h`, `fx_offsets.h` and `font.h`. It also checks that every map's warps, chests and NPCs can be reached.
- `tools/desktop.cpp`: runs the same game code on a PC with scripted input, screenshots, a pathfinding `go x y` command, and battle and dungeon-endurance simulations for balancing

## Building
1. `python3 tools/build.py` (needs Pillow and Mr.Blinky's `fxdata-build.py`, either placed in `tools/` or pointed to with `FXDATA_BUILD=`)
2. Compile `FirstSeal.ino` for **Arduboy FX-C** with the Arduboy homemade package (Arduboy2 + ArduboyFX).
3. Upload the sketch and `fxdata/fxdata.bin`, or open the .hex with `fxdata.bin` in Ardens.

The FX-C connects the flash chip to PE2. The original FX uses PD1. Build for the board you're flashing.

Desktop harness: `g++ -O2 game.cpp tools/desktop.cpp -o fs && ./fs fxdata/fxdata.bin out < script.txt`
