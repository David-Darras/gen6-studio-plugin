# The signs and the triggers of the map

> In [Gen6 Studio](https://github.com/David-Darras/gen6-studio), the page **World** (mode Events) edits the signs, the triggers and the warps of a map. Use this page to understand what the plugin reads.

A character is not the only thing that starts a script. A map also has
**signs** and **triggers**: zones of tiles that start a script.

| Event | When the script starts |
|---|---|
| Sign | The player presses {A} in front of the zone. |
| Trigger | The player walks in the zone, or pushes against it. |

The map has two more tables: the warps (they change the map) and the
interrupt triggers (the game checks them at each frame). The editor does not
change these two tables.

## Change them

Use Gen6 Studio (page **World**, mode Events). Studio writes the changes in
`overworld/events.bin`, in the folder of the game on the SD card. The plugin
reads the file at start-up and keeps 64 changes for all the maps.

The editor does not remove an event of the game. To disable one, give it the
script 65535, or move it to a place where nobody goes.

> **Warning:** A script number that the game does not know can freeze the
> game when the event starts. Use the number of a script of the game, or a
> number that your C++ script registers (see the tutorials about scripts).

## The fields

A **sign** has:

- **Script**: the number of the script to start.
- **Tile X**, **Tile Z**, **Width**, **Depth**: the zone, in tiles.
- **Height**: the height of the ground. The zone works for a player within
  one tile above or below this height.
- **Talk From**: the side where the player must stand.
- **Kind**: 0 is a normal sign. 1 works only from the front. The numbers 2 to
  10 need the player to look at the zone (boards, trees, circles).

A **trigger** has the same zone, and:

- **When**: 0 starts the script when the player walks in the zone. 5 to 8
  start it when the player pushes against the zone, up, down, left or right.
  9 to 12 are the four diagonals.
- **Condition Work** and **Value**: with a work of 0, the trigger always
  works. With another number, the trigger works only when this work of the
  game has the value. The story flags are works.

## The warps and the characters

Gen6 Studio also changes the **warps** (the zones that change the map) and the
**characters** of the map, in the mode Events. A warp
has a zone, a destination map and exit, and the direction of the exit. A
character has a tile, a direction, a script, a movement, a kind and
parameters (the first parameter of a trainer is its range). The editor does
not remove the warps or the characters of the game.

## The file

The file is binary and little-endian. It starts with a header of 8 bytes:

| Offset | Size | Value |
|---|---|---|
| 0 | 4 | The signature `MEVT`. |
| 4 | 2 | The version: 1. |
| 6 | 2 | The number of records. |

Each record has 72 bytes:

| Offset | Size | Value |
|---|---|---|
| 0 | 2 | The number of the map. |
| 2 | 1 | The kind: `S`, `T`, `W`, `C` or `D`. |
| 3 | 1 | 1 for a new event, 0 for a change of an event of the game. |
| 4 | 2 | The number of the event. |
| 6 | 2 | Not used. |
| 8 | 64 | 16 numbers of 4 bytes, with a sign. |

The meaning of the 16 numbers depends on the kind:

| Kind | Numbers |
|---|---|
| `S` (sign) | x, z, width, depth, height, script, talk_from, kind |
| `T` (trigger) | x, z, width, depth, height, script, work, value, when |
| `W` (warp), world units | x, y, z, width, depth, map, exit, facing, kind |
| `C` (character) | x, z, height, facing, script, movement, kind, range, parameter1, parameter2, hide_flag, model, trigger_x, trigger_z, trigger_width, trigger_depth |
| `D` (decoration) | x, z, height, facing, decoration |

The decoration is its place in the list of the Secret Base decorations. The
plugin puts at most 80 decorations.

## What the editor does not do

- It does not make a script. It starts the scripts that exist: those of the
  game, and those that you add with the C++ scripts.
- It leaves a map alone when this map has more than 40 signs or 40 triggers.
