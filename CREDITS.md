# Credits

DreamTelnet BBS by Craig Kohler.

The dial-up code, the VMU save helper, the soft-reset chord, and the
KallistiOS patches are from Rich Stokes' Dreamcast IRC and the surrounding
homebrew tree, used under the MIT license at commit `09a8f9a`:

https://github.com/richstokes/dreamcast-homebrew

Copyright (c) 2026 Rich Stokes

Rich Stokes' copyright covers the dial-up source, the VMU save helper, the
soft-reset helper, and the KallistiOS patches, taken from that tree.
KallistiOS itself is not part of the MIT license. It is fetched at build
time and remains under the KOS license. Notices for KallistiOS, newlib,
libgcc, the disc bootstrap, and the public-domain font are in
THIRD_PARTY_LICENSES.md.

The on-screen keyboard follows the layout of Rich Stokes' `osk.c` in
`dreamcast-browser` from the same MIT tree. The code in `src/osk.c` is a
new implementation of that idea.

The about screen also says: Based on Dreamcast IRC by Rich Stokes.

KallistiOS is the Dreamcast SDK this program is built with. It is a separate
project under the KOS license and is not included in this repository. The
license text and the author list are in THIRD_PARTY_LICENSES.md.

https://github.com/KallistiOS/KallistiOS

The on-screen CP437 glyphs are Daniel Hepper's public-domain font8x8
(https://github.com/dhepper/font8x8), doubled to 8 by 16. Hepper's set is
based on Marcel Sondaar's packing of IBM's public-domain VGA glyphs. A few
missing symbols were drawn for this project and are public domain too.

The startup chime and the connect tone are generated in `src/sound.c` from a
sine table. They are not recordings, and they are not taken from Sega or from
a modem.

Disc images are packaged with mkdcdisc from the Simulant project. The
bootstrap inside the disc is the BSD makeip code credited in
THIRD_PARTY_LICENSES.md.
