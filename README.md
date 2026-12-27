# CatPet

An animated Wayland desktop companion cat built with C++20, Qt 6 Quick, and LayerShellQt, themed to match the active Omarchy wallpaper palette.

## Features

- **Procedural animated cat rig** (`CatRig`) with cursor-tracking eyes, breathing, blinking, tail sway, ear twitches, mouth lip-sync, and mood-specific expressions/FX.
- **Custom mood modes** (`config/modes.json`): comes with `chill`, `lockin`, `happy`, and `hype` (plus an in-app **Mode Editor** to add or edit modes and lines).
- **Layer-shell overlay** (`catpet-overlay`): lives on the desktop overlay layer with a hover pill (`Say` / `Menu`), quick menu, and speech bubble.
- **CLI control** (`catpet`): control the running overlay over its local Unix socket (`$XDG_RUNTIME_DIR/catpet.sock`).

## Build & Install

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
cmake --install build --prefix ~/.local
```

Make sure `~/.local/bin` is on your `PATH`.

## Usage

```bash
catpet start                  # Launch catpet-overlay in the background
catpet say "Lock in."         # Make the cat speak custom text
catpet ask                    # Speak a random line from the active mode
catpet mode lockin            # Switch mode (chill, lockin, happy, hype)
catpet mode next              # Cycle to the next mode
catpet toggle                 # Show/hide the overlay
catpet status                 # Print current mode, visibility, and PID
catpet stop                   # Quit the overlay
```

## Offscreen Capture

To render deterministic frames of the QML overlay offscreen:

```bash
./build/catpet-capture --scenario moods,ui --out docs/frames
```
