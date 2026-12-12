# Fall of Duty Lite

An offline first-person shooter for **macOS, Linux, Windows and the ESP32-P4**. Play a three-mission campaign solo, share a screen with a friend on desktop, or take on bots. The CPU draws every frame, and the core game pack is just **4.00 MB**.

[Play on desktop](#play-on-desktop) · [Handheld setup](#handheld-setup) · [Controls](#controls) · [Mission guide](docs/player-guide.md#mission-guide) · [Desktop visuals](#desktop-visuals)

![Delta-1 and the Marsh family at sunset, with alien scouts over the Expo Center’s generator truck and radio dish](docs/images/operation-briar.jpg)

*Cover art rendered in Blender with the game’s desktop models. From left to right, Delta-1, Walt, Dr. Nora Marsh and Ben.* [See the sky texture and gameplay captures](#desktop-visuals)

## Play on desktop

You’ll need CMake 3.22+, Ninja, a C++17 compiler, zlib 1.2.9+ and SDL2 development files. The assets are included. Run these commands from the repository root.

```sh
cmake -S . -B build/host -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/host
./build/host/fod_host
```

On Windows, launch `build\host\fod_host.exe` from the repository root.

### Choose a mode

| To play | Choose |
| --- | --- |
| Solo story | **Campaign → Solo Campaign** |
| Split-screen story | **Local 2 Player → Campaign Co-op** |
| Split-screen duel | **Local 2 Player → Versus Duel** |
| Bot duel or three-way free-for-all | **Change Match** to pick the arena, opponents and difficulty, then **Start Match** |

**Playing together?** Connect two gamepads. Press **Start / +** on each, then confirm on Player 1’s pad. [Co-op tips and saves](docs/player-guide.md#playing-together)

## Operation Briar campaign

Dr. Nora Marsh’s radio dish drew an alien fleet to Colorado. Now she wants to use the same signal to send it away.

1. **Briar House** — Your helicopter is down. Find Nora, her son Ben and her father Walt before the evacuation flight leaves.
2. **Timberline** — Lure a scout into a remote logging basin and learn how the fleet picks its landing sites.
3. **The Array** — Take over the dish at **Summit Valley Expo Center**. Find the breaker, break through a crystal wall or drive a generator truck to the stadium. The Space Expo also left behind a couple of alien costumes.

**Jump straight to Mission 3** with `./build/host/fod_host --mission array`.

## Controls

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Move and look | WASD and mouse | Left and right sticks |
| Signal for story objectives | `F` | L1 / LB |
| Pick up supplies, collect alien gear or use the truck | `4` or ↑ | D-pad up |
| Equip or stow the Gravity Pulse | `G` or → | D-pad right |
| Pause and check the objective | `Esc` or `P` | Options / Menu / + |

[Full controls](docs/player-guide.md#controls) · [Finding supplies](docs/player-guide.md#supplies-and-alien-gear) · [Saving and continuing](docs/player-guide.md#saves-and-checkpoints)

## Desktop visuals

![The desktop campaign’s sunset sky texture with layered mountain ridges, coral clouds and the first stars](docs/images/desktop-sunset.png)

*A panorama of the sky texture generated in C++ for Briar House and the Expo Center.*

Desktop play defaults to **Enhanced**. Warm light wraps around faces and clothing, with cooler shadows and a soft highlight along the edges. For the original flat lighting, launch with `--look classic`.

<details>
<summary>Gameplay captures from the previous desktop update</summary>

![First-person view of the crash site outside Briar House before and after the scenery update](docs/images/briar-desktop.jpg)

These captures show the software renderer before the new sunset and character lighting. [More character and scenery comparisons](docs/images/desktop-art-comparison.jpg)

</details>

## Handheld setup

The handheld target is the **Guition JC4880P443C_I_W** with a wired DualShock 4. The [packaged campaign preview](https://github.com/AJ7-III/Fall-of-Duty-Lite/releases/tag/campaign-voices-preview-2) predates the Expo chapter. Keep the firmware and SD files from the same archive together.

Follow the [installation guide](INSTALL.md) or [build from source](BOARD.md#build-and-install). [Physical board testing is pending](BOARD.md#qualification-status).

The [core pack](assets/fall-of-duty.fodp.json) includes subtitles. The optional [voice bank](assets/campaign-voices.fodv.json) adds 121 recorded lines in 3.92 MB, bringing the two files to 7.93 MB on SD.

## Project links

[Developer guide](docs/development.md) · [Rendering and sound](QUALITY.md) · [Asset pipeline](ASSET_PIPELINE.md) · [Benchmarks](EVIDENCE.md) · [Browser project](https://github.com/AJ7-III/Fall-of-Duty)

[MIT license](LICENSE) · [Third-party credits](THIRD_PARTY_NOTICES.md)
