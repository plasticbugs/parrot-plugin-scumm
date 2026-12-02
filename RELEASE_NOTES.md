Changes since 0.2.16:

- Fixes the full-screen flashes and most of the stray lines on consoles without the Super Game Module.
- When the console misreads a byte from the cart, the stray tile, wrong border colour or stray sprite it leaves now goes away within about a second, even while speech plays.
- USB keyboards and mice are now polled in software, the fix that got some USB pads working behind a hub.

It's made with frank-quest by Mikhail Matveev (GPL-3.0), which runs Cabal, a fork of ScummVM by the ScummVM and Cabal authors (GPL-2.0-or-later), with MAME's OPL emulator (LGPL-2.1), FatFs by ChaN and TinyUSB (MIT). The plugin is under the GPL-3.0. The README and THIRD-PARTY.md have the full credits.

Source: https://github.com/plasticbugs/parrot-plugin-scumm/tree/v0.2.19
