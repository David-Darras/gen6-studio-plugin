# Tutorials

Each tutorial is a short procedure with code that you can copy.
Do the tutorials in order the first time. Later, use them as a reference.

**The data work needs no code.** [Gen6 Studio](https://github.com/David-Darras/gen6-studio) edits the species, the moves, the abilities, the items, the types, the trainers, the wild Pokémon, the shops, the texts, the music and the models. These tutorials are only for what no page can set: your own product, menu pages and hooks in C++.

Before you start, build the plugin one time:
[Getting started](../getting-started/01-install-the-tools.md).

| # | Tutorial | You learn to |
|---|---|---|
| 1 | [Create your ROM hack](01-create-your-rom-hack.md) | Make your own product and build it. |
| 2 | [Add a menu page](02-add-a-menu-page.md) | Show your own options in the menu. |
| 3 | [Add a hook](03-add-a-hook.md) | Replace a function of the game. |

## Conventions of the tutorials

- `myhack` is the name of your product. Use your own name.
- The code is for Alpha Sapphire v1.4.
- Each tutorial gives the files to change and the code to add.
- After each tutorial, build with `make myhack` and test in the game.
- A path of the menu, like **World > Location**, is a path of the overlay
  (`gen6_studio_plugin-release.3gx`).
