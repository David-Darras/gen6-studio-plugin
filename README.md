> [!WARNING]
> **This is not a stable version. Read this before you download.**
>
> - **Back up your save first.** This version can corrupt it.
> - **The game or your console can crash.** This is normal for now: I have not finished porting, testing and debugging everything.
> - **Do not start your ROM hack yet.** For now, only experiment. I will say here when a stable version is ready.

<div align="center">

# Gen6 Plugin

**Change Pokémon X, Y, Omega Ruby and Alpha Sapphire while they run, without changing a game file.**

![Version](https://img.shields.io/badge/version-8.0.0-4f46e5.svg)
![License](https://img.shields.io/badge/license-GPL--3.0-blue.svg)

<img src="assets/readme/menu.png" width="250" alt="The menu of the plugin over the overworld">
<img src="assets/readme/new-pokemon.png" width="250" alt="A new Pokémon in battle">
<img src="assets/readme/world-overlay.png" width="250" alt="The tiles of the overworld drawn on the ground">

</div>

## What is it?

A `.3gx` plugin that runs inside the game, on a 3DS with Luma3DS or on the Azahar emulator.
It is also a C++ library to write your own ROM hack.

**You do not want to write code?** Use **[Gen6 Studio](https://github.com/David-Darras/gen6-studio)**, the editor.
The plugin reads the changes that you make in it.

| Game | Version | Title id (SD folder) | Build command | Status |
|---|---|---|---|---|
| Alpha Sapphire | 1.4 | `000400000011C500` | `make -j8` | Main game |
| Omega Ruby | 1.4 | `000400000011C400` | `make GAME=OR -j8` | Experimental |
| X | 1.5 | `0004000000055D00` | `make GAME=X -j8` | Experimental |
| Y | 1.5 | `0004000000055E00` | `make GAME=Y -j8` | Experimental |

## Install (Windows, step by step)

You need your own copy of the game, with its update.

### 1. Install devkitPro (the compiler)

1. Download `devkitProUpdater` from the [releases page](https://github.com/devkitPro/installer/releases) and run it.
2. Select **3DS Development**. Keep the folder `C:\devkitPro`.

### 2. Tell devkitPro where 3gxtool is

3gxtool makes the `.3gx` file. Open `C:\devkitPro\msys2\etc\pacman.conf` with Notepad,
add these lines at the end, then save:

```ini
[thepixellizeross-lib]
Server = https://thepixellizeross.gitlab.io/packages/any
SigLevel = Optional

[thepixellizeross-win]
Server = https://thepixellizeross.gitlab.io/packages/x86_64/win
SigLevel = Optional
```

### 3. Build the plugin

Open **MSYS2** from the Start menu (**devkitPro > MSYS2**). Type the next commands in this window,
not in the Windows command prompt. Press Enter after each one, and answer `Y` to the questions.

```bash
pacman -Sy
```

```bash
pacman -S 3gxtool git
```

```bash
cd /c/
```

```bash
git clone https://github.com/David-Darras/gen6-studio-plugin.git
```

```bash
cd gen6-studio-plugin
```

Then type **the command of your game** (see the table above). For Alpha Sapphire:

```bash
make -j8
```

The result is `C:\gen6-studio-plugin\gen6_studio_plugin-release.3gx`.

> **Important:** the file has the same name for every game. A plugin built for one game
> does not work on another one. For Pokémon X, type `make GAME=X -j8`, not `make -j8`.

### 4. Put the plugin on the SD card

Copy the `.3gx` file to `luma/plugins/<title id of your game>/`. Make the folders if they do not exist.
Keep only **one** `.3gx` file in this folder.

- **Azahar:** **File > Open Azahar Folder**, then open `sdmc`. Then enable
  **Emulation > Configure > System > Enable 3GX Plugin Loader**.
- **3DS console:** copy to the SD card. In the Rosalina menu (**L + Down + Select**), enable **Plugin Loader**.

### 5. Play

Start the game, then press **Start** to open the menu.

### The menu does not open?

1. The build command does not match the game (see step 3). Build again with the correct one.
2. The update is not installed: check the version of the game in the table.
3. The plugin loader is disabled, or the folder has a wrong title id.

More problems: [Troubleshooting](docs/getting-started/05-troubleshooting.md).

## Other ways and more

- [Install on Linux](docs/getting-started/01-install-the-tools.md#linux-debian-ubuntu)
- [Build without installing anything](docs/getting-started/06-build-without-devkitpro.md) (GitHub or Docker)
- [Documentation](docs/README.md) and [tutorials](docs/tutorials/README.md) to write your own ROM hack

## Use of AI

I did all the reverse engineering of the game myself, with IDA Pro: the addresses, the structures, the formats of the files and how the game works. I also wrote the base of this project by myself, before I used AI: most of the code, the architecture in layers and the domains.

Today I use an AI coding assistant (Claude, by Anthropic) for three jobs:

- to write the documentation and the Doxygen comments;
- to make the large refactors much easier;
- to add new features faster, on top of the code and the architecture that already exist.

I read and review the changes, and I test them in the game. I can debug and reverse the game alone, and I do not need the AI for that.

## Credits and license

- **David Darras (ZettaD)**: author.
- [3gxtool](https://gitlab.com/thepixellizeross/3gxtool) by ThePixellizerOSS. The start-up code of the plugin
  (`lib/src/boot`) comes from [CTRPluginFramework](https://gitlab.com/thepixellizeross/ctrpluginframework), by the same team.
- [Luma3DS](https://github.com/LumaTeam/Luma3DS), [devkitPro](https://devkitpro.org) and [Azahar](https://azahar-emu.org).

Gen6 Plugin is free software under the [GNU General Public License v3.0](LICENSE).
Pokémon is a trademark of Nintendo, Game Freak and The Pokémon Company. This project is not linked to them
and does not contain the game.
