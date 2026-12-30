# Ghost of Yōtei PC Port

> [!IMPORTANT]
> Please note this still very early in development contributing is very very welcomed. Game is not tested on 2.002 yet. But some community members are helping me going through it. You are welcomed to help or wait till I get the new version which I hope 0.5.0 solve most of the bugs. Thanks for your patience 
> 
Ghost of Yōtei PC port, written on top of KytyPS5 with custom patches.

> [!IMPORTANT]
> Unofficial fan project, not affiliated with Sony Interactive Entertainment or Sucker Punch Productions. This repository contains no game files. You need your own legally obtained copy of the game (PPSA26344, version 01.512.000). The launcher also knows version 02.002.000, which is hardly tested yet.

## Status

Work in progress, but playable. Tested on one PC: RTX 3070 Ti 8 GB, Ryzen 7 5700X3D, 32 GB RAM, Quality mode, rendered at 1792x1008, output 2560x1440, with ray tracing and DLSS.

- Calm scenes: about 28 to 40 FPS
- Busy scenes and fights: about 17 to 24 FPS
- The first start and new areas stop or hitch while new shaders are built. They are kept, so it gets better the more you play.
- Visuals are soo clear at the moment

These are real frames, without generated ones, from our own play sessions. Your numbers will differ.

> [!INFO]
> Help Needed, If you played long enough that made your shaderlist bigger be a good guy and open a PR for it to help new players with a smoother gameplay
## Features

**Picture**
- DLSS in place of the game's FSR 3 (`--fsr3-to-dlss`)
- Ray tracing on the GPU's own hardware (`--native-rt`)
- Frame generation with AMD FidelityFX (`--frame-generation`)
- Patches for the resolution and the 30 FPS cap of the Quality mode, see [game_patches](game_patches/README.md)
- Shadow maps and stencil buffers that the game clears or writes in unusual ways are handled

**Shaders**
- Shaders, pipelines and the driver's cache are kept between starts (`--shader-cache`)
- A list of every shader met, which rebuilds missing ones before the game starts (`--shader-list`)
- An automatic pause that holds the game only for large shaders (`--auto-pause-on-compile`)

**Speed**
- Vulkan commands are recorded and submitted on a thread of their own, and other threads prepare draws and dispatches ahead
- Compute work such as cloth can run on a separate queue of the card (`KYTY_ASYNC_COMPUTE=1`)
- The card reads many values itself that the CPU used to wait for
- The game's copies, command packets and bone matrices are written without an exception for each protected page
- The finest level of large compressed textures is left out to save video memory (`--skip-texture-levels 0` turns this off)

**Stability**
- Broken texture descriptions are shown as empty textures instead of ending the game
- A controller can be switched on before or after the start

## Running it

1. Download the zip from the [releases](https://github.com/alielmorsy/yotei-port/releases) and unpack it into a folder of its own.
2. Start `YoteiLauncher.exe`. Put your game into the empty `game` folder beside it, or choose the folder where you have it.
3. With an NVIDIA RTX card, get DLSS with the button on the launcher's Versions page. It comes from NVIDIA and is not part of the zip.
4. Press Play.

Everything stays in that one folder:

| Name | What it is |
|---|---|
| `YoteiLauncher.exe` | The launcher. It also finds new versions and can install older ones. |
| `kyty_emulator.exe` | The emulator. It can be started without the launcher and uses the same settings. |
| `config.json` | All settings, see [docs/config.md](docs/config.md) |
| `game` | Your game |
| `game_patches` | Extra patches, see [game_patches](game_patches/README.md) |
| `fsr`, `dlss` | AMD's and NVIDIA's libraries |
| `versions` | Other versions of the emulator |
| `_SaveData`, `_PipelineCache` | Your saves; compiled shaders and the list of shaders. All versions share them. |

### Without the launcher

`kyty_emulator.exe` reads `config.json` in the folder it is started in. Environment variables win over that file, and options on the command line win over both. For example:

```powershell
.\kyty_emulator.exe --game "<path to your game>" --no-fullscreen
```

### Options

| Option | What it does |
|---|---|
| `--config <file>` | Another settings file than `config.json` |
| `--game <folder>` | The game's folder |
| `--update-dir <folder>` | Folder with the files of an update, also `eboot.bin`. They are used in place of the game's. |
| `--game-patch <file>` | One of the files in [game_patches](game_patches/README.md). Can be given several times. |
| `--fsr3-to-dlss` | Runs DLSS in place of the game's FSR 3 |
| `--dlss-preset <A-O>` | DLSS preset, the model's own by default |
| `--native-rt` | Uses the GPU's ray tracing hardware |
| `--frame-generation` | Shows generated frames between real ones. Delays the picture by half a frame. |
| `--frame-generation-max <1-100>` | At most this many generated frames per 100 real ones, 20 by default |
| `--shader-cache` | Keeps compiled shaders and pipelines |
| `--shader-list` | Remembers shaders and rebuilds missing ones at the start |
| `--no-background-shaders` | After an update, does not renew the stored shaders while you play |
| `--auto-pause-on-compile` | Holds the game for large shaders only. Small ones can cause a hitch, or an object that shows up late. |
| `--pause-on-compile` | Holds the game for every shader, so nothing is missed |
| `--skip-texture-levels <0-4>` | How many of the finest levels of large textures are left out, 1 by default. 0 is the sharpest and needs the most video memory. |
| `--readback-linear-images` | Lets the CPU see images the card wrote. Recommended for this game. |
| `--no-splash`, `--skip-notice-screen` | Skip the splash screen and the logos at the start |
| `--fullscreen`, `--hdr` | Borderless full screen, HDR10 output |
| `--perf-overlay` | Shows FPS and transfers |
| `--printf-direction <Silent, Console or File>` | The game's own log, off by default. It gets large. |

`--help` lists all of them. Every on/off option has an opposite, such as `--no-fullscreen`.

Keys: `F2` shows or hides the overlay, `Shift+F2` its details. `F7` lets the mouse move the camera, `F8` changes which player the keyboard controls.

### Environment variables

Most speed-ups are on by default. The launcher has the most useful switches under System, Advanced; they are kept in `config.json`. These are worth knowing:

| Variable | Default | What it does |
|---|---|---|
| `KYTY_READ_AHEAD=1` | off | A helper thread reads shader tables ahead. Recommended. |
| `KYTY_ASYNC_COMPUTE=1` | off | Cloth and similar work on a separate compute queue. Recommended. |
| `KYTY_AUTO_PAUSE_WAIT_WORDS` | 20000 | From which size on a shader pauses the game. Higher means fewer pauses and more hitches; we use 90000. |
| `KYTY_AUTO_PAUSE_DRAW_WORDS` | 60000 | The same for draws that can be left out until their shader is ready; we use 90000. |
| `KYTY_AUTO_PAUSE_SUM_WORDS` | 30000 per build thread | The same for all shaders that are waited for at once; we use 270000. |
| `KYTY_PAUSE_MAX_MS` | 4000 | How long one such pause can last at most. The compiles go on in their own threads either way, so a longer hold only costs the scene: the game is let go and holds again a moment later. `0` holds for as long as the driver needs, which is what it did before. |
| `KYTY_PAUSE_BUDGET_MS`, `KYTY_PAUSE_WINDOW_MS` | 4000 of 10000 | The most that may be spent holding within a window. A new area can take a minute of compiles; without a budget the picture stands still for all of it. `0` is no limit. |
| `KYTY_PAUSE_COOLDOWN_MS` | 1000 | How long the game runs at least between two holds that were cut short. |
| `KYTY_WARMUP_THREADS` | all | Threads that fill the shader cache before the game starts. `KYTY_SHADER_THREADS` is there to leave cores to the game while you play; it does not hold the cache back any more. |
| `KYTY_LARGE_TEXTURE_SIZE` | 2048 | A texture must be at least this wide or tall for `--skip-texture-levels` to leave its finest level out. `512` to `8192`; anything else or unset is `2048`. `512` lets a 1024 or 2048 texture keep only its 256 px level, which saves the most memory on a 4 GB card at the price of soft textures. |
| `KYTY_TEXTURE_VRAM_MB` | auto | How much of the graphics card block-compressed textures may take before new ones go to system memory. `0` or unset is automatic: on NVIDIA cards of 8 GB or less the driver keeps host-placed textures on the card while there is room; other vendors keep two thirds of the card for textures; above 8 GB textures may take all but 7.5 GB. |
| `KYTY_KEEP_TEXTURES_MB` | 512 | Idle textures that stay prepared for reuse, in MB. `0` frees them by age alone. Lower it if the card is always full; the 4 GB suggestion uses 128. |
| `KYTY_PERF_LOG=0` | on | Turns off the statistics that are written to stderr every two seconds |
| `KYTY_MEMORY_MAP=60` | off | Every so many seconds, writes to stderr what the game's 12.4 GB of memory are used for: how much is in RAM, unused, in textures or buffers, or still as it was read from a file. Values that need 30 s without a change are 0 at first. |
| `KYTY_TRIM_TEXTURES=0` | on | Keeps textures in RAM that the graphics card has too. Without it, they make room while less than 8 GB are available. |
| `KYTY_FAST_WRITES=0` | on | Goes back to exceptions for the game's copies. Try it if objects flicker. |
| `KYTY_FULL_ROWS=0` | on | Lets the CPU read which table rows the tile shaders use. Try it if light is wrong. |
| `KYTY_IMAGE_FILLS` | `0` | `3` clears the game's motion vectors as on the console. Under suspicion of turning the picture black for good. `1` also clears other images directly instead of loading them. |
| `KYTY_UPSCALE_GUARD` | `1` | Replaces broken numbers (NaN, infinity) in what DLSS, FSR and frame generation are given. They can turn the scene black for good. `1` checks the motion vectors, `2` also colour and exposure, `0` nothing. |
| `KYTY_HUDLESS=0` | on | With `--frame-generation`: gives AMD's library only the finished picture, so the game's UI moves along with the camera in generated frames |
| `KYTY_DEPTH_BIAS=0` | on | Goes back to the old depth bias of shadow maps |

### A graphics card with 4 GB

The game wants more than it has, so the work is to keep it from taking memory back: the driver
doing that, and the textures being read into RAM afterwards, are the freezes that are not the
shaders'. In order:

- No ray tracing and no frame generation. Both are memory first, frames second.
- A small render size. What the screen shows is `--screen-width`; what the card draws is set by the
  launcher under Picture, or by a file of `game_patches` such as `res1080-render-only.json`. The fast
  scale draws at 768x432 and upscales to 1080p (the performance scale draws at 1024x576), which is
  where a 4 GB card has room to breathe.
- `--skip-texture-levels 3` and `KYTY_LARGE_TEXTURE_SIZE=512`, which lets 1024- and 2048-wide
  compressed textures go down to their 256 px level (4096-wide ones keep 512 px, and 512-wide ones
  drop to 256 px). This takes the texture working set from about 900 MB to about 300 MB, which is
  what keeps the card from taking memory back every frame. The world looks soft up close; if that is
  too much, set `graphics.largeTextureSize` back to `1024` or choose a larger render size.
- World detail "Minimal" in the launcher: LOD scale 0.1, one sun shadow view instead of two, small
  objects cast no shadow above 0.15, and one lamp shadow instead of two. This cuts the number of
  draws per frame, which is the other half of the work on a 4-core-class laptop processor.
- `KYTY_PAUSE_MAX_MS=2000 KYTY_PAUSE_BUDGET_MS=3000`, so that a burst of compiles holds the game for
  two seconds at a time instead of twenty, with at least a second of play between holds.
- `graphics.keepTexturesMb` 128 instead of the default 512 leaves less memory sitting in idle
  textures; `graphics.textureVramMb` stays at 0 for the automatic texture placement described above.
- `graphics.asyncCompute` is on in the 4 GB suggestion, so cloth runs on the card's separate compute
  queue beside the picture.
- On a 4 GB card the emulator also keeps only a sixth of the card as prepared blocks and caps the
  texture pool's pinned blocks to two blocks, so a `.levels` file from a fuller configuration cannot
  reserve 1.5 GB before the game draws. Empty blocks go back at once while the card is over its
  budget, and old buffers leave the cache after a fixed number of seconds instead of frames, so a
  slow scene change no longer keeps the previous area in video memory.
- Frame generation is turned off on cards with 5 GB of video memory or less even if an older
  `config.json` still enables it (`KYTY_FRAME_GENERATION=1` forces it on).
- The launcher's "Suggest for this PC" does all of it: with an emulator that reads `config.json` it
  writes these settings there, and starts an older emulator with the matching environment variables
  and options.

The long part of a first run, and of the first visit to a new area, is the shader cache: 900 and more
shaders are built once and stored in `_PipelineCache`. Before the game starts, the stored shader list
is rebuilt with every processor thread (`KYTY_WARMUP_THREADS`, all by default) instead of the live
compile limit, so that work finishes sooner. The very first start still has to build shaders it has
never seen while the game runs; the pause limits keep those from stopping the picture for long, and
later starts reuse what was stored.

### Known problems

- With frame generation, the game's UI is part of the generated picture.
- 8 GB of video memory is only just enough. Textures can be reloaded when the scene changes.
- The first minutes after a start are slower.
- The game holds itself while the driver builds a shader, and the log says so: `Game paused ... for
  shader compilation`. `KYTY_PAUSE_MAX_MS` and its friends bound that; see above.

## Building

Windows, 64 bit. You need:

- Visual Studio 2022 or its Build Tools with **Desktop development with C++**
- LLVM with `clang-cl` (`cl.exe` is not supported), CMake and Ninja
- `glslang` in the `PATH`, for example with `vcpkg install "glslang[tools,opt]:x64-windows"`

In an **x64 Native Tools Command Prompt for VS 2022**:

```bat
git clone --recursive https://github.com/alielmorsy/yotei-port.git
cd yotei-port
cmake -S . -B _Build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DKYTY_BUILD_LAUNCHER=OFF -DKYTY_ENABLE_LTO=ON
cmake --build _Build/windows --parallel --target kyty_emulator
cmake --install _Build/windows --prefix _Build/package
```

The emulator is in `_Build/package`.

The launcher is a C# program in `yotei_launcher` with targets of its own. It needs the .NET SDK 8 or newer:

```bat
cmake --build _Build/windows --target yotei_launcher
cmake --build _Build/windows --target run_yotei_launcher
```

The first builds it next to `kyty_emulator.exe`, the second builds both and starts it. In Git Bash, `tools/package.sh _Build/windows <new folder>` makes the complete folder and the zip.

## Credits and license

[GPL-2.0](LICENSE), like KytyPS5. Based on [KytyPS5](https://github.com/KytyPS5/KytyPS5) and [Kyty](https://github.com/InoriRus/Kyty).

- [Erlou93/KytyPS5-Yotei](https://github.com/Erlou93/KytyPS5-Yotei) (Erlou): the command recorder and the resolution and performance patches.
- [KytyPS5-GTA](https://github.com/simnJS/KytyPS5-GTA) (TheCruZ and contributors): `rangeSet.h`.
- Ideas and findings from AnyKyty (Jan Slegl, Simon), AnyPS5 (TheBlenDed, Simon), Jetsku/KytyPS5 and others. The commit messages and source comments name them in each place.
