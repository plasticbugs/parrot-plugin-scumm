Fixes the full-screen flashes and most of the stray lines on consoles without the Super Game Module.

- The console now reads each frame's picture from the same part of the cart as the code that draws it. Before, it switched between two parts of the cart on almost every read, and without the Super Game Module that sometimes put garbage over the whole screen for a frame.
- Without the Super Game Module the console now and then misreads a byte from the cart and leaves a stray tile, a wrong border colour or a stray sprite. The picture, the pointer and the video settings now put themselves right within about a second, while speech plays too.
- USB keyboards and mice are now polled in software, the same fix that got some USB pads working behind a hub.
