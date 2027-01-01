<img width="1920" height="1080" alt="Original vs rebuilt, with logo" src="https://github.com/user-attachments/assets/9444401f-2edd-4fbd-9c57-c61a5d3344e0" />


# Jumping Take Off

**Build Propeller Arena 1.1 for your computer from your own copy of the game.**

Propeller Arena was finished for the Dreamcast in 2001 and never released. Jumping Take Off turns your copy into an enhanced game for Mac, Windows, Linux and Steam Deck.

## Download

Get the builder for your computer from this repository's **Releases** page.

| Your computer | File |
|---|---|
| Mac with Apple chip, macOS 11 or later | Jumping Take Off Mac (Apple Silicon).zip |
| Mac with Intel chip, macOS 10.14 or later | Jumping Take Off Mac (Intel).zip |
| Windows 10 or 11 | Jumping Take Off Windows.exe |
| Linux, 64-bit, Ubuntu 22.04 or similar and later | Jumping Take Off Linux.AppImage |

## What you need

Your own complete copy of Propeller Arena **V1.006** (September 11, 2001), as either:

- a disc image: `.gdi`, `.cue`, `.cdi`, `.iso`, `.bin` or `.chd`
- the folder from the Preflight app

Packed copies (`.zip`, `.7z`, `.rar`) work as they are. **The game's disc and music are not included.**

## Build your game

1. **Add your copy.** Drop it on the window, or choose it.
2. **Pick your versions.** Mac (Apple Silicon), Mac (Intel), Linux, Windows, or all four. Any computer can build all of them.
3. **Press Build.** It usually takes about a minute. Open Show Details to follow along.

Each version needs about 0.7 GB of free space. Packed copies need up to 2.5 GB more while they're being unpacked.

The finished game needs no other files. Your copy is only read, never changed.

## What you get

| Version | What it builds |
|---|---|
| Mac | An app. Built on Windows or Linux, it comes as a `.zip` to open on the Mac. |
| Windows | One Setup `.exe` |
| Linux and Steam Deck | One AppImage |

## What's in the game

- Ray traced shadows and reflections on supported graphics cards
- Widescreen and ultrawide, up to 120 fps, and HDR
- 5.1 surround sound
- Online cross-play with Dreamcast and GameCube
- Button icons that match your controller, plus mouse and keyboard
- Restored textures, made from the game's own art
- Upgraded secret characters and a brand new team, Wunderwaffle
- Retro Mode, which brings back the original look

## How it works

The builder checks your disc, makes the songs from it, and puts them together with the game for each system. The new programs, restored art, and added planes, pilots and voices are included in encrypted form. The files on your disc are the key that opens them.

## First launch

The builder isn't signed, so your computer will warn you the first time.

- **Mac:** open it once, then go to System Settings > Privacy & Security > Open Anyway. On older versions of macOS, right-click it and choose Open.
- **Windows:** choose More info > Run anyway.
- **Linux:** allow the file to run as a program in its Properties, then open it.

## If something goes wrong

- **My copy isn't recognized.** It has to be the complete V1.006 disc. Copies that were shrunk or changed won't work.
- **Not enough space.** Free some up, or build fewer versions at once.
- **Something else?** Open an issue with your system, your graphics card and what happened. If the game itself has the problem, attach its `log.txt`.

## Credits and legal

An unofficial fan project, not affiliated with or endorsed by SEGA. Propeller Arena and Dreamcast belong to their owners. The games you build are for your own use, so please don't pass them on.

The textures were enlarged with an AI upscaler, then matched back to the original colors and shapes. Licenses for the libraries used are in the `third` folder.
