# Credits

DreamTelnet BBS by Craig Kohler.

The dial-up code, the VMU save helper, the soft-reset chord, and the
KallistiOS patches are from Rich Stokes' Dreamcast IRC and the surrounding
homebrew tree, used under the MIT license at commit `09a8f9a`:

https://github.com/richstokes/dreamcast-homebrew

Copyright (c) 2026 Rich Stokes

The about screen also says: Based on Dreamcast IRC by Rich Stokes.

KallistiOS is the Dreamcast SDK this program is built with. It is a separate
project under its own BSD-like license and is not included in this repository.

https://github.com/KallistiOS/KallistiOS

The on-screen CP437 glyphs are Daniel Hepper's public-domain font8x8, doubled
to 8 by 16. That font traces to IBM's public-domain VGA glyphs.

The startup chime and the connect tone are generated in `src/sound.c` from a
sine table. They are not recordings, and they are not taken from Sega or from
a modem.

Disc images are packaged with mkdcdisc from the Simulant project.
