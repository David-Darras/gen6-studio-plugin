# Gen6 Plugin documentation

This documentation helps you to make your own ROM hack of Pokémon Alpha Sapphire
with the Gen6 Plugin library. You do not need to know reverse engineering.

**Start with [Gen6 Studio](https://github.com/David-Darras/gen6-studio).** It is a desktop editor for all the data of the game
(species, moves, abilities, items, types, trainers, maps, wild Pokémon, shops, texts, music, models, scripts)
and for the features of the plugin. It needs no code. You need some C++ only for a new mechanic that no page of
Studio can set.

## Getting started

Do these steps in order.

1. [Install the tools](getting-started/01-install-the-tools.md): devkitPro, 3gxtool, Git.
2. [Build the plugin](getting-started/02-build-the-plugin.md): download the code and type `make`.
3. [Run the plugin](getting-started/03-run-the-plugin.md): on the Azahar emulator or on a 3DS console.
4. [Set up your editor](getting-started/04-set-up-your-editor.md): code completion and the API reference.
5. [Troubleshooting](getting-started/05-troubleshooting.md): the common problems and their solutions.
6. [Build without devkitPro](getting-started/06-build-without-devkitpro.md): build on GitHub or with Docker.

## Concepts

Read these pages to understand the code.

- [Architecture](concepts/architecture.md): the library, the products, the domains, the start of the plugin.
- [Hooks and addresses](concepts/hooks-and-addresses.md): how the plugin changes the game.
- [Game structures](concepts/game-structures.md): how the plugin reads the data of the game.
- [The battle engine](concepts/battle-engine.md): moments, reactions and mutations.
- [Scripts](concepts/scripts.md): the scripts of the game and the C++ scripts.
- [The menu](concepts/menu.md): pages and entries.
- [The texts of the game](concepts/game-text.md): the markers of the colors and the pauses.
- [The world overlay](concepts/world-overlay.md): colors on the ground for the tiles, the events and the trainers.
- [Settings](concepts/settings.md): the values that change how a feature works.

## Tutorials

Short procedures with code that you can copy.
See [the list of the tutorials](tutorials/README.md).

| Tutorial |
|---|
| [1. Create your ROM hack](tutorials/01-create-your-rom-hack.md) |
| [2. Add a menu page](tutorials/02-add-a-menu-page.md) |
| [3. Add a hook](tutorials/03-add-a-hook.md) |

## Reference

- [Glossary](reference/glossary.md): the meaning of each term.
- [Writing rules](reference/writing-rules.md): the style of the code, of the comments and of the documentation.
- [Tests](reference/tests.md): the tests on a computer and the check of the singletons.
- **API reference:** type `doxygen` in the project folder, then open `doxygen/html/index.html`.
