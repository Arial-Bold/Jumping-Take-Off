<img width="1920" height="1080" alt="Original vs rebuilt, with logo" src="https://github.com/user-attachments/assets/9444401f-2edd-4fbd-9c57-c61a5d3344e0" />


# Jumping Take Off

Builds Propeller Arena 1.1 for Mac (Apple Silicon), Mac (Intel), Linux and Windows from your own copy of the game. The builder itself runs on the same four systems. To use it you need the disc image (V1.006) or the folder from the Preflight app, packed or not.

## Put it on GitHub

1. Make a new, empty repository on GitHub (without a README).
2. Put this folder there. With GitHub Desktop: File > Add Local Repository > this folder > "create a repository" > Commit > Publish. In a terminal, in this folder:

       git init -b main
       git add .
       git commit -m "Jumping Take Off 1.1"
       git remote add origin ADDRESS_OF_YOUR_REPOSITORY
       git push -u origin main

The folder `.github` must come along. Finder hides it; Command-Shift-Period shows it. No file is over GitHub's limits, so Git LFS isn't needed.

## Build the four builders

Actions > Build > Run workflow. Each finished run lists four files at the bottom of its page:

- `Jumping Take Off Mac (Apple Silicon).zip`
- `Jumping Take Off Mac (Intel).zip`
- `Jumping Take Off Linux.AppImage`
- `Jumping Take Off Windows.exe`

They are kept for 3 days (`retention-days` in `.github/workflows/build.yml`), because together they take about 430 MB. The workflow makes no release.

One at a time, on a Linux computer: `bash build.sh mac-arm` (or `mac-intel`, `windows`, `linux`). The result is in `dist`. Linux needs Ubuntu 22.04 and the packages named in `build.yml`.

## What is in here

| Folder | |
|---|---|
| `core` | reads the disc, opens packed copies, makes the songs, puts the games together |
| `ui` | what the window says and does, and the Linux window |
| `mac`, `windows`, `linux` | the windows and the packaging for each system |
| `content` | everything the builder adds to the player's files, in one encrypted file cut into five |
| `third` | libraries by others, with their licences |
| `icon` | the icon |

**The encrypted file** holds the finished 1.1 programs for all four systems and the added art, pilots, voices and other additions. It can only be opened with a matching copy of the game: the key is worked out from two large files on the disc, and isn't stored here. It holds no songs and no whole file from the disc; the builder takes those from the player's copy. But the programs are made from the game's decompiled code, and the changed pictures and models still contain small original pieces. The GitHub build doesn't open it, it only packs it into the builders. A new version of the game needs a new encrypted file, which can't be made from this folder.

The builders are not signed with a paid certificate. Mac: open once, then System Settings > Privacy & Security > Open Anyway. Windows: More info > Run anyway.

`third/sources` holds libarchive 3.7.2, XZ Utils 5.4.5, zlib 1.3 and bzip2 1.0.8 with Ubuntu 24.04's security fixes, and libchdr. `linux/runtime` is the AppImage project's starter. The build downloads the compiler (Zig, from PyPI), Pillow (also from PyPI) and rcodesign (from GitHub, checked against its checksum).
