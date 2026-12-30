# config.json

One file holds the settings of the emulator and the launcher. The emulator reads `config.json` in its working directory, or the file given with `--config <file>`. With a game set there, or a game in the folder `game`, it starts without any option.

Later sources win:

1. built-in defaults
2. `config.json`
3. environment variables named `KYTY_...`
4. the command line

An option without a value can also be turned off on the command line: `--no-fullscreen`, `--no-shader-cache`. `--splash` and `--trophy-notifications` undo `--no-splash` and `--no-trophy-notifications`. `kyty_emulator --help` lists all options.

## Rules

- Every setting is optional. `""` means "not set".
- Relative paths count from the folder of `config.json`.
- In paths, write `/` or `\\`, not a single `\`.
- Unknown settings give one warning and are left out.
- A wrong value stops the start with exit code 1 and names the setting.

## Example with every setting

These are the launcher's settings, not the built-in defaults.

```json
{
  "version": 1,
  "game": { "folder": "game", "updateFolder": "", "patch": "game_patch.json", "addContentFolder": "", "language": 1, "skipIntro": true, "userName": "Kyty" },
  "display": { "width": 2560, "height": 1440, "fullscreen": true, "hideCursor": true, "hdr": false, "stretch": false, "presentMode": "Mailbox", "gpu": -1, "vblankFrequency": 60, "overlay": true },
  "upscaling": {
    "dlss": { "enabled": true, "folder": "", "preset": "" },
    "fsr": { "folder": "" },
    "frameGeneration": { "enabled": true, "maxPercent": 20 }
  },
  "graphics": { "rayTracing": true, "skipTextureLevels": 1, "largeTextureSize": 0, "textureVramMb": 0, "keepTexturesMb": 512, "readbackLinearImages": true, "asyncCompute": false, "tessellation": false, "occlusionQueries": true, "relaxedShaderFloat": false, "lastParticleCount": false },
  "advanced": {
    "asyncEarlyLabels": true, "upscaleGuard": 1, "fastImageClears": true, "narrowImageStages": true, "skipEmptySubmits": true, "loadInPlace": true, "emitterLoads": 3,
    "rayTracingEarly": true, "uniformDescriptors": true, "vectorLoads": true, "drawSpin": 100, "protectGapPages": 64, "uploadGapPages": 32, "chunks": 0
  },
  "shaders": {
    "cache": true, "list": true, "background": true, "onDemand": true, "threads": 8, "warmUpThreads": 0, "readAhead": true,
    "pauseOnCompile": {
      "mode": "auto",
      "auto": { "waitWords": 90000, "drawWords": 90000, "sumWords": 270000, "leaveOutDraws": true, "skipNonPausing": true },
      "maxMs": 4000, "cooldownMs": 1000, "budgetMs": 4000, "windowMs": 10000
    }
  },
  "audio": { "output": "TV", "3d": false, "microphone": "" },
  "controller": { "lightColor": "", "vibration": 100, "speakerVolume": 50, "keyboardPlayer": 0, "keymap": { "Square": "Mouse:Left", "Pad:Square": "West", "MouseLook": "On" } },
  "trophies": { "notifications": true, "seconds": 6 },
  "cpu": { "amd": false },
  "log": { "output": "Silent", "file": "_kyty.txt", "performance": false },
  "arguments": [],
  "environment": {},
  "launcher": {}
}
```

## Notes

| Setting | Meaning |
| --- | --- |
| `game.folder` | Game folder, ELF or ZArchive. Not set: the folder `game`, if it or the update folder holds `eboot.bin`. |
| `game.updateFolder` | Folder with the files of an update, laid out like the game folder, also `eboot.bin` and `sce_sys/param.json`. A file there is used in place of the game folder's; all others come from the game folder. It must exist, and is looked through once at the start. Also `--update-dir <folder>`. |
| `game.patch` | Patch file. It must exist. |
| `game.skipIntro` | Skips the emulator's splash screen and the game's logos and notices. |
| `display.presentMode` | `Fifo`, `Mailbox` or `Immediate`. |
| `display.gpu` | Number of the graphics card, `-1` for automatic. |
| `upscaling.dlss` | Runs DLSS in place of the game's FSR3. `preset`: a letter from `A` to `O`. |
| `upscaling.dlss.folder` | Folder with `nvngx_dlss.dll`. Not set: `dlss`, then the folder of `config.json`, then `dlss` next to the program. |
| `upscaling.fsr.folder` | Folder with `amd_fidelityfx_loader_vk.dll`. Not set: `fsr`, then the folder of `config.json`, then `fsr` next to the program. |
| `graphics.lastParticleCount` | Only Ghost of Yotei 1.512. The game reads how many particles are alive in each effect and waits for the graphics card to know. `true` gives it the last finished count plus what was added since, so it does not wait; some effects still make it wait. Particles then stop or start again a few frames late. Off by default; also `KYTY_LAST_PARTICLE_COUNT=1`, and `2` waits as usual and compares the counts in the performance log. |
| `graphics.asyncCompute` | Runs the cloth work of Ghost of Yotei on a separate queue of the card, beside the picture. Off by default, on in the suggested 4 GB setup; also `KYTY_ASYNC_COMPUTE=1`. |
| `graphics.largeTextureSize` | A texture must be at least this wide or tall for `skipTextureLevels` to leave its finest level out. `0` or unset: 2048. Other values: 512 to 8192; anything else falls back to 2048. A 4 GB card has room for fewer textures than the game wants, and most of what it lacks are 1024 and 2048-class ones, so `1024` finds memory that `skipTextureLevels` alone never reaches (`512` keeps 256 px levels for those sizes, and 512-wide textures drop to 256, saving about 500 MB more on the 4 GB suggestion). The price is that more of them look soft up close. `KYTY_LARGE_TEXTURE_SIZE`. |
| `graphics.textureVramMb` | How much of the card block-compressed textures may take before new ones go to system memory. `0` or unset: automatic. On a card above 8 GB, textures may take all but 7.5 GB; on an NVIDIA card of 8 GB or less they are placed host-preferred and the driver keeps them on the card while there is room; on other vendors' cards of 8 GB or less they may take two thirds of the card, leaving the rest for render targets and buffers. `KYTY_TEXTURE_VRAM_MB`. |
| `graphics.keepTexturesMb` | Textures that the game still has in memory stay made for this many MB, so that a scene change does not build them again. 512 by default (128 on a suggested 4 GB setup). `0`: idle textures leave by their age alone, as before. Lower it if the card is always full. `KYTY_KEEP_TEXTURES_MB`. |
| `upscaling.frameGeneration.enabled` | On cards with 5 GB of video memory or less frame generation stays off, even with `true`; `KYTY_FRAME_GENERATION=1` forces it on. |
| `advanced` | Fine tuning of the emulator. The values above are the built-in ones and right for most; change them to look for a fault or to compare speed. |
| `advanced.asyncEarlyLabels` | Only with `graphics.asyncCompute`: lets the card wait for the separate queue, instead of the emulator. |
| `advanced.upscaleGuard` | Replaces broken numbers in what DLSS, FSR and frame generation are given; they can turn the scene black. `0`: off. `1`: in the motion vectors, once per frame. `2`: also in colour and exposure, slower. |
| `advanced.fastImageClears` | Clears images of the format R16G16 SNORM directly instead of loading them. |
| `advanced.narrowImageStages` | Lets the card wait for fewer stages between passes. `false`: the older, wider waits. |
| `advanced.skipEmptySubmits` | Sends no empty command lists to the card. |
| `advanced.loadInPlace` | Reads what only the processor wrote without waiting for the card. |
| `advanced.emitterLoads` | The same for the particle emitters of Ghost of Yotei 1.512. `0`: off, `1`: only the proven places, `3`: all. |
| `advanced.rayTracingEarly` | Treats ray tracing geometry as still again once it has not changed for a while. |
| `advanced.uniformDescriptors`, `advanced.vectorLoads` | Shorter shader code. A change builds shaders anew. |
| `advanced.drawSpin` | Microseconds a helper thread stays awake for the next draw, up to 100000. |
| `advanced.protectGapPages`, `advanced.uploadGapPages` | Memory pages between two changed places up to which both are handled in one step: when pages are protected again (`0`: no limit), and when data goes to the card. |
| `shaders.threads` | Threads that build shaders. `0`: one less than the processor has. |
| `shaders.background` | An update of the emulator can change how shaders are built. The game then starts with the stored ones, and new ones are built at low priority while you play; the next start uses them. Needs `shaders.cache` and `shaders.list`. `false`: the stored ones stay as they are. On by default; also `KYTY_BACKGROUND_SHADERS=0` or `--no-background-shaders`. To build everything anew before the game starts, delete the `.shaders` files in `_PipelineCache`, but keep the `.shaderlist`. The work stops when the `.bin` file there comes near its size limit (3.5 GiB, or `KYTY_DRIVER_CACHE_COMPACT_MB`); the log says so. Keep the folder `GLCache` beside it: with it a start makes a `.bin` that has grown to twice its size (and over 1 GiB) anew in seconds, without it only at the limit, which takes many minutes. Do not run older versions of the emulator on the same folder: they throw most of the stored shaders away. |
| `shaders.onDemand` | A start loads the shader pipelines that the last four sessions used, and the game loads any other from `_PipelineCache` when it needs it, which takes a few milliseconds at most. `false` loads all at the start, which takes several GB of memory. Needs `shaders.cache`. On by default; also `KYTY_PIPELINES_ON_DEMAND=0` or `--no-pipelines-on-demand`. The file `.shaders.used` there names what was used; it can be deleted, and the next start then checks every pipeline. |
| `shaders.pauseOnCompile.mode` | `auto` holds the game only for large shaders, `always` for all, `never` for none. |
| `shaders.pauseOnCompile.auto` | Sizes in SPIR-V words above which `auto` holds the game: for a shader the game waits for (`waitWords`), for a draw (`drawWords`), and for everything being built (`sumWords`). `leaveOutDraws` leaves small draws out until their shader is there. `skipNonPausing` does so for more of the draws, those whose shader is too small to pause for (up to `waitWords`). |
| `shaders.pauseOnCompile.maxMs` | How long one of those holds can last at most, 4000 ms by default. The driver compiles go on either way, so a longer wait only costs the scene: the game is let go and holds again a moment later if it must. `0`: no limit, which is how it was before. `KYTY_PAUSE_MAX_MS`. |
| `shaders.pauseOnCompile.cooldownMs` | The least the game runs between two holds that were cut short, 1000 ms by default. `0`: no cooldown. `KYTY_PAUSE_COOLDOWN_MS`. |
| `shaders.pauseOnCompile.budgetMs`, `shaders.pauseOnCompile.windowMs` | The most that may be spent holding within a window: 4000 ms of any 10000 ms by default. Two areas of Ghost of Yotei can take a minute of compiles; without a budget the picture stands still for all of it. `0` turns the budget off; `windowMs` `0` does too. `KYTY_PAUSE_BUDGET_MS`, `KYTY_PAUSE_WINDOW_MS`. |
| `shaders.warmUpThreads` | Threads that fill the shader cache before the game starts, which is the long part of a first run and of the first visit to a new area. `0`: all that the processor has. `KYTY_WARMUP_THREADS`. The live compiles of `shaders.threads` go on while you play and therefore leave cores to the game; these do not, because nothing of the game runs yet. |
| `audio.output` | `TV`, `AVReceiver`, `SoundBar` or `Headphones`. |
| `controller.lightColor` | `#RRGGBB`. Not set: the game chooses. |
| `controller.keymap` | Same names as `--keymap`. |
| `log.output` | `Silent`, `Console` or `File`. |
| `log.performance` | Prints performance statistics. |
| `arguments` | Any other command line option, one list entry per word: `["--gpu-assisted-validation"]`. |
| `environment` | Any other `KYTY_` variable: `{ "KYTY_GPU_PROFILE": "1" }`. |
| `launcher` | Only for the launcher; the emulator skips it. |

If DLSS or frame generation is on but its DLL is missing, the emulator prints a warning and runs without it.

## A card with 4 GB

The launcher's "Suggest for this PC" does all of this by itself. By hand, the settings that
matter are these, and in this order:

```json
{
  "graphics": { "rayTracing": false, "skipTextureLevels": 3, "largeTextureSize": 512, "textureVramMb": 0, "keepTexturesMb": 128 },
  "upscaling": { "frameGeneration": { "enabled": false } },
  "shaders": { "pauseOnCompile": { "mode": "auto", "maxMs": 2000, "cooldownMs": 1000, "budgetMs": 3000, "windowMs": 10000 } },
  "launcher": { "scale": "fast", "detail": "minimal" }
}
```

- Nothing that costs video memory: ray tracing and frame generation are the first to go. A hold of the game is
  cheap next to a scene whose textures the driver has taken back.
- `display.width` and `display.height` are what the screen shows; what the card draws is below it. Set the
  render size in the launcher under Picture (or with the game patch `res1080-render-only.json`), because the
  game's own table starts at 4K. On 1080p, the fast scale draws at 768x432 and the performance scale at
  1024x576. World detail `minimal` draws fewer objects and shadow views than `low`.
- The collector that lets textures go now works from a share of what the card grants, and a 4 GB card keeps
  only a small, capped set of prepared blocks instead of reserving two thirds of the card; `largeTextureSize`
  512, `keepTexturesMb` and `textureVramMb` above go further than that. If textures look too soft, raise
  `largeTextureSize` to `1024` or choose the performance scale.
- The game holds itself while the driver builds a new shader. `maxMs`, `cooldownMs`, `budgetMs` and `windowMs`
  bound that. A card that is full adds to the same picture: the log line `Game paused` is the emulator's
  doing, and a long frame with `texture trimming` or `video memory` in it (F2, or `log.performance`) is the
  card's.
- The first start is slow whatever the settings are: 900 and more shaders are built once and stored in
  `_PipelineCache`. Before the game starts, the stored shader list is rebuilt with every processor thread
  (`shaders.warmUpThreads` 0, the default); `shaders.threads` only limits the live compiles during play. Play
  through a new area once and the second visit is fast.
