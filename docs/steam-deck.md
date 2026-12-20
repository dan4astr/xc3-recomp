# Steam Deck OLED

This branch (`deck-1`) of the fork is made for one machine: a Steam Deck OLED in its dock, on a large 4K TV. It starts from [jmars125/xc3-recomp](https://github.com/jmars125/xc3-recomp) 0.2.22 and has not been tested on any other PC, on Windows or on a Steam Deck LCD.

## How it runs

With the settings below the game holds 30 fps in the open world, in battles and in Colony 4, one of the heaviest places. The 3D scene is drawn at 1440x812, FSR 3.1 rebuilds it to 1920x1080, and the TV scales that to 4K. The interface is drawn at 1080p.

The first time something happens it can stutter: the first time you collect ether, the first transformation in a battle. After that it is smooth.

Measured with a script that turns the camera in three heavy places, two runs each: 29.9 to 30.2 fps with the limit at 30.

The setup this was played on:

- Steam Deck OLED, docked, 4K TV, the game's output at 1920x1080
- SteamOS tweaked with SDWEAK, including its Mesa build (RADV 26.2.0-devel). Stock SteamOS has not been tested and may be slower
- Game update 2.2.1 with the add-on content
- The game and the port compiled with profile-guided optimisation, which the setup does not do. For the game's own code it gave 1 to 2 %

## Settings

In `xc3.ini`, next to the game:

```ini
[frame rate]
fps_limit = 30
frame_queue = 0

[performance]
vk_recorder = 1
split_draws = 600
split_us = 4000
rt_dcc = 0

[display]
fullscreen = 1
window_size = 1920x1080
output_res = 1920x1080
render_scale = 75
upscaler = fsr3
sharpness = 50
vk_present = fifo
dynamic_res = 0
frame_gen = off
```

The Linux setup does not contain FSR 3. `python tools/fetch_upscalers.py --linux <game folder>` downloads AMD's libraries and builds the loader. It needs CMake and a C++20 compiler, which SteamOS does not have, so run it in a container such as Distrobox. Without FSR 3 the log says so and the game uses its own reconstruction.

## What changed

Fixed:

- Dark squares around footprints on sand ([#108](https://github.com/jmars125/xc3-recomp/issues/108)). The footprint shader takes the square root of a negative number and saturates it. The Switch makes 0 of that, RADV kept the NaN and it went into the ground's normals. `FClamp` is now `NClamp`.
- Black holes flashing in the grass for one frame. The game computes every blade twice, in two shaders, and the driver rounded one of them differently.
- Pre-rendered movies that turned into a slide show, in about one start out of four. The GPU's late write-back erased the flag that asks for the next movie frame. After the fix, 24 runs out of 24 were smooth.
- The picture breaking up for a frame or two when a cutscene cuts to another camera. FSR 3 mixed the old view into the new one. The fix is [oakosb's pull request 126](https://github.com/jmars125/xc3-recomp/pull/126), checked here on the Deck with frames captured around every cut.
- The sea turning white for one frame, in tiles or all at once, more often at low frame rates. When a frame was sent to the GPU in parts (`split_draws`), every part copied the game's latest writes again, so a later part overwrote buffers the GPU was still reading for an earlier one with the next frame's data. Each buffer is now copied once per submission. On a save on the boat, 0 white flashes in 4 runs of 5.5 minutes, against 3 to 15 per run before. `XC3_SHADOW_ONCE=0` turns the fix off.
- A controller that did nothing until it was moved to first place in Steam. The gamepad you press is now the one in use.
- `render_scale = 100` drew the scene at half the size per side. It now draws all of it.

Faster:

- About 2000 image layout changes a frame less.
- The 3840x2160 reconstruction target is filled only when something reads it.
- Less CPU time lost in short waits and in log lines nobody reads.
- Closing the game takes 0.5 s instead of 3 s.

Added:

- FSR 3.1 on Linux. The loader is [oakosb's pull request 124](https://github.com/jmars125/xc3-recomp/pull/124). This branch adds the shader hashes for RADV and pins version 3.1.
- `upscaler = native`: the scene at full size, with FSR 3.1 only smoothing it.
- The date and time in the log every 10 seconds, so a bug can be found by the time it happened.

## Known problems

- `rt_dcc = 1` gains about 2 fps but shows flickering squares on rocks. Leave it at 0.
- In one cutscene a character disappeared for a moment and came back. The cause is not known yet.
- After quitting the game, Steam sometimes stays on the last frame. `systemctl --user restart steam-launcher.service` over SSH brings it back without a reboot.

The fixes were found and written with Claude Code and tested on the Deck by playing the game.
