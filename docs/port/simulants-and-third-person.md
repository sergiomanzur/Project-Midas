# Simulants and the third-person camera

Both features are on by default in the PC and Android builds (`-DGE_MODDED_CHEATS`, CMake option
`GE_MODDED_CHEATS`); turn the option off for stock behaviour. They come from GoldenEye 007 Plus
(the simulant AI in `src/game/mpbots.c`) and are reworked for this port.

## Settings

All settings are `midas.ini` keys in `[display]`, shown in the game's own menus:

| Key | Where | Values |
| --- | --- | --- |
| `mp_bots` | Multiplayer setup > Gameplay Options (right column) | 0 to 8 computer players |
| `mp_bot_difficulty` | same | 0 Very Easy, 1 Easy, 2 Normal, 3 Hard, 4 Very Hard, 5 Extreme |
| `camera_view` | Options > Gameplay > General Settings > Camera | 0 First Person, 1 Third Person Close, 2 Third Person Shoulder, 3 Third Person Far |

`camera_view` applies to every mode. It is ignored in demo playback, which always replays the
first-person camera it was recorded with.

With `mp_bots` above 0 a single human can start a multiplayer match (free-for-all scenarios only;
team scenarios need real sides). Simulants have no team.

## How it works

* **Which rules apply** follows the game mode, not the number of viewports: `MP_RULES()` /
  `SP_RULES()` in `src/game/mprules.h`. One human against simulants is multiplayer.
* **Simulants** are ordinary `ChrRecord`s driven only by `mpbots.c` (guard AI lists never run for
  them). Hooks in `chr.c`, `chraction.c`, `chrprop.c`, `explosion.c`, `bondview2.c`, `radar.c`
  and the stage-load code size the chr and animated-model pools for them.
* **Third person** (`src/game/thirdperson.c`) backs the gameplay camera off from the first-person
  eye along the view, with a wall check against the floor plan, so the crosshair keeps pointing at
  what a shot from the eye hits. The body is the player's own chr: multiplayer already has one;
  in single player it is created in gameplay and given back around cutscenes, which expect the
  stock disposable body. The first-person gun is not drawn while the body is shown.

## 64-bit builds

Setup files keep their prop definitions in the N64 layout (4-byte pointers). On a 64-bit host
`port/src/lp64_setup.c` expands them to the host structs at stage load; the field map is generated
from the compiler's own struct layouts by `scripts/port/gen_lp64_setup.py`
(`port/generated/lp64_setup_ops.h`). Re-run it after changing a record struct in `src/bondtypes.h`.

## Known limits

* Third person in single player: the body's held weapon draws with the wrong texture (also on the
  32-bit build); the first-person gun is hidden.
* The shoulder camera is offset a little from the eye, so a shot at point-blank range lands
  slightly off the crosshair.
* Campaign co-op and the other Plus features (new maps, map maker, mirrored levels) are not part
  of this port.
