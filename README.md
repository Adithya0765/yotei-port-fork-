# Ghost of Yōtei PC Port

> [!IMPORTANT]
> This is still very early in development, and contributing is very welcome. From 0.6.0 on, only version 02.002.000 of the game is supported. Thanks for your patience!
> 
Ghost of Yōtei PC port, written on top of KytyPS5 with custom patches.

> [!IMPORTANT]
> Unofficial fan project, not affiliated with Sony Interactive Entertainment or Sucker Punch Productions. This repository contains no game files. You need your own legally obtained copy of the game (PPSA26344, version 02.002.000).

## Status

Work in progress, but playable. Tested on one PC: RTX 3070 Ti 8 GB, Ryzen 7 5700X3D, 32 GB RAM, Quality mode, rendered at 1792x1008, output 2560x1440, with ray tracing and DLSS.

- Calm scenes: about 28 to 40 FPS
- Busy scenes and fights: about 17 to 24 FPS
- The first start and new areas stop or hitch while new shaders are built. They are kept, so it gets better the more you play.
- Visuals are soo clear at the moment

These are real frames, without generated ones, from our own play sessions. Your numbers will differ.

FSR 4 needs an AMD card and was tested by one player only, iko14. With an AMD card the launcher sets up what he played on his PC (RX 7900 XT 20 GB, Ryzen 7 9800X3D, 32 GB RAM), at the first start and with "Suggest for this PC". It aims for at least 30 FPS and prefers a good picture over more frames:
- Output 3840x2160, rendered at 2560x1440 with FSR 4 Lite, full detail, ray tracing, no generated frames, even frame times. At one place in the field it held an even 34 FPS on a 240 Hz screen. Long sessions and fights are not measured.
- On screens below 200 Hz the limit is 30 FPS. AMD cards slower than an RX 7900 or RX 9070 render at 1920x1080 for a 4K picture. Both are estimates, not tests.

> [!INFO]
> Help Needed, If you played long enough that made your shaderlist bigger be a good guy and open a PR for it to help new players with a smoother gameplay. Shader lists are named by GPU lane width (`<title>.v1.wave32.shaderlist` on 32-lane cards, `<title>.v1.wave64.shaderlist` on 64-lane cards) and are automatically adapted across 32-lane and 64-lane GPUs.
## Features

**Picture**
- DLSS in place of the game's FSR 3 (`--fsr3-to-dlss`)
- FSR 4 in place of the game's FSR 3 (`upscaling.fsr.enabled`), only with an AMD card. The launcher chooses it there by itself, with the lite model. Without it, or when it fails, the game's own FSR 3 runs, as on every other card
- Even frame times (`display.flipsWhenReady` with `display.maxFps`), a switch in the launcher and on by itself with an AMD card
- NVIDIA Reflex (`display.reflex`), off by default and not measured yet
- Ray tracing on the GPU's own hardware (`--native-rt`)
- Frame generation with AMD FidelityFX (`--frame-generation`)
- Frame generation with NVIDIA DLSS on a GeForce RTX 40 or 50 (`--frame-generation-method dlss`), with files that you get from NVIDIA, see `upscaling.streamline.folder` in [docs/config.md](docs/config.md). Not tested yet
- Patches for the resolution and the 30 FPS cap of the Quality mode, see [game_patches](game_patches/README.md)
- Shadow maps and stencil buffers that the game clears or writes in unusual ways are handled

**Shaders**
- Shaders, pipelines and the driver's cache are kept between starts (`--shader-cache`)
- A list of every shader met, which rebuilds missing ones before the game starts (`--shader-list`), named by the GPU's compute lane width (`wave32` or `wave64`) and automatically adapted across 32-lane and 64-lane GPUs
- Automatic 64-lane compute path on GPUs that support native 64-lane subgroups, falling back to two 32-lane halves on 32-lane GPUs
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
3. With an NVIDIA RTX card, get DLSS with the button on the launcher's Versions page. It comes from NVIDIA and is not part of the zip. FSR 4 for AMD cards is in the zip.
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
| `KYTY_PAUSE_MAX_MS=2000` | off | How long one hold for compiles may last, in milliseconds. The compiles of a new area are built one after another, so a hold there is their sum: 77 s of one run. Past this the game runs again. |
| `KYTY_PERF_LOG=0` | on | Turns off the statistics that are written to stderr every two seconds |
| `KYTY_STATE_CHECKS=1` | off | Looks over the graphics state of every draw and writes what the emulator cannot do. It costs the thread that records the frame on every draw of it, so it is for looking for a fault, not for measuring a frame rate. On in a build made for validation, and in a run that dumps pictures |
| `KYTY_TESS_CAP=16` | off | The highest tessellation level the card may use, of its own or the game's: fewer patches from every draw at once, with no setting of the game touched. |
| `KYTY_MEMORY_MAP=60` | off | Every so many seconds, writes to stderr what the game's 12.4 GB of memory are used for: how much is in RAM, unused, in textures or buffers, or still as it was read from a file. Values that need 30 s without a change are 0 at first. |
| `KYTY_TRIM_TEXTURES=0` | on | Keeps textures in RAM that the graphics card has too. Without it, they make room while less than 8 GB are available. |
| `KYTY_GC_RAMP=0` | on for cards under 6 GB | How soon idle textures leave the card as memory runs out: ever sooner from the critical amount to the whole budget. On a 4 GB card those two are about half a gigabyte apart, so the collector decides everything in one step; by default it now starts from the pressure amount instead, where it still has room to choose. `0` goes back, and `MEMORY_POLICY` in the log says which is in use and how many frames had nothing left to promise. |
| `KYTY_FAST_WRITES=0` | on | Goes back to exceptions for the game's copies. Try it if objects flicker. |
| `KYTY_FULL_ROWS=0` | on | Lets the CPU read which table rows the tile shaders use. Try it if light is wrong. |
| `KYTY_IMAGE_FILLS` | `0` | `3` clears the game's motion vectors as on the console. Under suspicion of turning the picture black for good. `1` also clears other images directly instead of loading them. `gpuBackend.imageFills` in `config.json` is the same as `3`; the launcher turns it on with an AMD card, where other pictures shone through moving things without it. |
| `KYTY_UPSCALE_GUARD` | `1` | Replaces broken numbers (NaN, infinity) in what DLSS, FSR and frame generation are given. They can turn the scene black for good. `1` checks the motion vectors, `2` also colour and exposure, `0` nothing. |
| `KYTY_HUDLESS=0` | on | With `--frame-generation`: gives AMD's library only the finished picture, so the game's UI moves along with the camera in generated frames |
| `KYTY_SPARSE_BDA` | `1`, on AMD cards `0` | Gives memory only to the used parts of a table of addresses on the card. AMD's driver loses the device with it. `0` gives the whole table memory, 768 MB; `--skip-texture-levels` then does nothing. |
| `KYTY_DEPTH_BIAS=0` | on | Goes back to the old depth bias of shadow maps |
| `KYTY_SCENE_PACING=0` | on | With `--frame-generation`: shows each frame a fixed time after it is ready, and not as far apart as the game moved its scene |
| `KYTY_FAST_FORMATTED=0` | on | Disables the fast grouped path for indirect formatted buffer loads. Try it if a formatted buffer shader hangs or renders wrong. |
| `KYTY_NARROW_BARRIERS=0` | on | Restores full shader-barrier memory masks instead of narrowing `S_BARRIER` to accessed memory domains. |
| `KYTY_VECTOR_STORES=0` | on | Disables coalescing multi-component raw buffer stores under robust buffer access. |
| `KYTY_SURGICAL_FMA=1` | off | Opt-in taint-safe FMA fusion (applies `NoContraction` only to float ops feeding precision-sensitive consumers when full `KYTY_FUSE_MAD` is off; skipped for BVH/RayQuery shaders). |

### A graphics card with 4 GB

The game wants more than a 4 GB card has, and what the emulator does about that is mostly a choice
between two bad options: the driver takes memory back - which stops the game while Windows hands it out
again - or textures and buffers leave the card and come back every few frames, which is work the picture
does not need. A measured run at 1920x1080 out of 768x432 on an RTX 3050 Laptop of 4 GB spent 57 of its
108 slow seconds with the thread that reads the game's command lists on a core, and named the card in 2
of them: the limit was the emulator's own work, not the graphics hardware. What follows is what a small
card can be told from here.

- Ray tracing costs video memory before it costs frames. The launcher's "Suggest for this PC" turns it on
  for any RTX card, of any size, so look at the box after using it. The same goes for frame generation,
  which the suggestion enables whenever AMD's library is present: neither has a memory check in front of
  it, and both need room this card does not have.
- What the card draws is the `Scale` of the launcher ("performance" is 1024x576, "fast" 768x432); what the
  screen shows is `Output`. A file of `game_patches`, such as `res1080-render-only.json`, holds both.
  `v2.002-res1080-render768x432.json` locks the render size of version 02.002.000 to 768x432, which is what
  DLSS calls performance at 1920x1080 output: a third less for the card to shade, and the picture is still
  the one the upscaler was asked for. Of two files that change the same place, only the first applies.
- Tessellation is where a 4 GB card and this game disagree: the console asks for levels up to 64, which is
  22 million patches in a busy area of Ghost of Yōtei, and they are the largest of the shader compiles as
  well. `gpuBackend.tessellationCap` (or `KYTY_TESS_CAP`) 16 stands between the card and that request: the
  hull shader clamps its factors with the number, so near geometry is less subdivided and nothing else
  about the picture or the settings changes. It costs no shader compile, because it is a constant of the
  draw and not a choice of the pipeline.
- `graphics.skipTextureLevels` 2 or 3 leaves the finest level of large compressed textures out, which is
  the largest single saving of the three and the one that costs sharpness. `graphics.keepTexturesMb`
  (or `KYTY_KEEP_TEXTURES_MB`) 128 instead of the default leaves less memory sitting in idle textures,
  and `KYTY_TEXTURE_VRAM_MB` says how much of the card block-compressed textures may take before new ones
  go to system memory; 0 leaves that to the driver, which on a full card means moving them back and forth.
- `KYTY_ASYNC_COMPUTE=1` runs the cloth work on a separate queue of the card. Recommended in general, and
  the launcher leaves it off, so set it if the game's own suggestion is what you started from.
- `KYTY_TRIM_TEXTURES` is on by default and does real work on a machine with 16 GB of RAM: it gives Windows
  the pages of textures that the card has too whenever less than 8 GB are free, which on such a machine is
  nearly always. The bytes stay valid and come back from the page file, so nothing is lost but time on a
  thread that runs below normal; it is what keeps the driver able to allocate. `KYTY_MEMORY_MAP=60` writes
  what the game's memory is doing in RAM, which is how to see how much of it is texture copies.
- A shader the driver has never built holds the game still while it is built. The size thresholds
  (`KYTY_AUTO_PAUSE_WAIT_WORDS` and its two friends) decide which shaders are worth holding for and which
  draws are left out instead. How long *one* hold may last was not one of the questions it asked: the
  drivers build a new area's dozen large pipelines one after another, and a run stood still for 77 s at a
  time, 93 s of its 550. `KYTY_PAUSE_MAX_MS` (or `shaders.pauseOnCompile.maxHoldMs`) 2000 answers it — past
  the bound the game runs again, the compiles finish behind it, and the game waits only for the pipeline it
  actually needs, which is what it does when no hold is asked for at all. The first visit to an area is the
  slow one either way; the shader cache under `_PipelineCache` makes the second quick.
- To tell a frame that is busy from a frame that is waiting, put `"gpuProfileGroups": true` under
  `gpuBackend` in `config.json`, or give `--gpu-profile-groups` on the command line. The launcher writes
  `KYTY_GPU_PROFILE=0` into the game's environment, so from the launcher the settings file is the only
  way to reach it. The log then has `GPU_BUSY` and `GPU_SPLIT` lines with the shaders that took the most
  time, and `KYTY_GUEST_MARKERS=1` names the groups after the passes of the game itself. A whole log
  reads as one line per page with `python3 tools/logreport.py _kyty.txt`.

### Known problems

- With frame generation, the game's UI is part of the generated picture.
- 8 GB of video memory is only just enough. Textures can be reloaded when the scene changes.
- The first minutes after a start are slower.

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

## Contributors

Thank you to everyone who made this port better:

<a href="https://github.com/iko14" title="iko14"><img src="https://github.com/iko14.png?size=128" width="64" height="64" alt="iko14"></a>
<a href="https://github.com/WonderingViper" title="WonderingViper"><img src="https://github.com/WonderingViper.png?size=128" width="64" height="64" alt="WonderingViper"></a>
<a href="https://github.com/havocrrr" title="havocrrr"><img src="https://github.com/havocrrr.png?size=128" width="64" height="64" alt="havocrrr"></a>
<a href="https://github.com/GenePoz" title="GenePoz"><img src="https://github.com/GenePoz.png?size=128" width="64" height="64" alt="GenePoz"></a>
<a href="https://github.com/guoqingzeng9610-eng" title="guoqingzeng9610-eng"><img src="https://github.com/guoqingzeng9610-eng.png?size=128" width="64" height="64" alt="guoqingzeng9610-eng"></a>
<a href="https://github.com/selebate" title="selebate"><img src="https://github.com/selebate.png?size=128" width="64" height="64" alt="selebate"></a>
<a href="https://github.com/SAM33D" title="SAM33D"><img src="https://github.com/SAM33D.png?size=128" width="64" height="64" alt="SAM33D"></a>
<a href="https://github.com/burdukowsky" title="burdukowsky"><img src="https://github.com/burdukowsky.png?size=128" width="64" height="64" alt="burdukowsky"></a>
<a href="https://github.com/Jackich2" title="Jackich2"><img src="https://github.com/Jackich2.png?size=128" width="64" height="64" alt="Jackich2"></a>

## Credits and license

[GPL-2.0](LICENSE), like KytyPS5. Based on [KytyPS5](https://github.com/KytyPS5/KytyPS5) and [Kyty](https://github.com/InoriRus/Kyty).

- [Erlou93/KytyPS5-Yotei](https://github.com/Erlou93/KytyPS5-Yotei) (Erlou): the command recorder and the resolution and performance patches.
- [KytyPS5-GTA](https://github.com/simnJS/KytyPS5-GTA) (TheCruZ and contributors): `rangeSet.h`.
- Ideas and findings from AnyKyty (Jan Slegl, Simon), AnyPS5 (TheBlenDed, Simon), Jetsku/KytyPS5 and others. The commit messages and source comments name them in each place.
