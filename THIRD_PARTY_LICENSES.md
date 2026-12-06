# Third-party licenses

DreamTelnet BBS itself is MIT. See [LICENSE](LICENSE). Copyright (c) 2026
Craig Kohler and Copyright (c) 2026 Rich Stokes.

The 1.1.0 disc is free to copy. This file is the credit the other pieces ask
for. Nothing here is Sega's code, and the sounds and the logo are original.

## What is in the disc

`dreamtelnet-bbs.elf` is linked with:

- This project's own code, under the MIT license.
- KallistiOS 2.3.0, commit `6b1248c4df60a31f1459c40576c02670a522f046`, plus
  the patches in `tools/kos/patches`. KallistiOS uses the KOS license below.
- newlib 4.6.0.20260123, the C library from the Dreamcast toolchain.
- libgcc from GCC 15.2.0, under the GCC Runtime Library Exception.

`dreamtelnet-bbs.cdi` is that ELF plus a homebrew bootstrap (IP.BIN) produced
by mkdcdisc's makeip. The bootstrap is the BSD code credited below. mkdcdisc
itself is not shipped.

Not linked, and not included: lwIP, picoTCP, and Flycast.

## KallistiOS

KallistiOS is fetched at build time. It is not copied into this repository.
The binary form has to carry the KOS license. The text below is
`doc/license/LICENSE.KOS` from the commit named above.

The authors asked to be credited. From that tree's AUTHORS file, under the
normal KOS license:

- Megan Potter: 1997, 2000, 2001, 2002, 2003, 2004
- Lawrence Sebald: 2005–2024
- Sam Steele: 2004
- Gil Megidish: 2002
- Florian Schulze: 2002
- Walter van Niftrik: 2005
- Donald Haase: 2008, 2014, 2023, 2024, 2025
- Andrew Kieschnick: 2000, 2001, 2002, 2003
- Jordan DeLong: 2000, 2001, 2002
- Bero: 2002
- Kazuaki Matsumoto: 2002
- Anders Clerwall (scav): 2001
- Nick Kochakian: 2002, 2004
- Vincent Penne: 2004
- Roger Cattermole: 2002
- Paul Boese: 2002
- Brian Paul: 1999, 2000, 2001
- Josh Pearson: 2013, 2014, 2015, 2016
- Joe Fenton: 2016
- Stefan Galowicz: 2016, 2017
- Luke Benstead: 2020, 2021, 2022, 2023
- Eric Fradella: 2023, 2024, 2025, 2026
- Falco Girgis: 2023, 2024, 2025, 2026
- Ruslan Rostovtsev: 2014, 2016, 2023, 2024, 2025
- Colton Pawielski: 2023
- Andy Barajas: 2023, 2024, 2026
- Paul Cercueil: 2023, 2024, 2025, 2026
- Matt Slevinsky: 2025
- TapamN: 2025

https://github.com/KallistiOS/KallistiOS

```
All of the documentation and software included in the KallistiOS Releases
is copyrighted (C) 1997-2024 by Megan Potter, Lawrence Sebald, and others (as
noted in each file).

Copyright (C) 1997-2024 KallistiOS Contributors. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:
1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.
3. Neither the name of Cryptic Allusion nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE AUTHORS AND CONTRIBUTORS ``AS IS'' AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHORS OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
SUCH DAMAGE.
```

## Patches

`tools/kos/patches` are the changes from Rich Stokes' Dreamcast homebrew at
commit `09a8f9a`, used under the MIT license (Copyright (c) 2026 Rich Stokes).
They are applied to KallistiOS at build time. The patched kernel code in the
binary stays under the KOS license.

## newlib

The C library is newlib 4.6.0.20260123. newlib is a collection: each file
keeps the notice in its own source. Unless a file says otherwise, these are
the default terms from newlib's `COPYING.NEWLIB`. They allow redistribution.
The debug paths in the 1.1.0 ELF include `dtoa.c`, whose own notice is the
David M. Gay / Lucent license, also permissive.

```
Copyright (c) 1994-2009  Red Hat, Inc. All rights reserved.

This copyrighted material is made available to anyone wishing to use,
modify, copy, or redistribute it subject to the terms and conditions
of the BSD License.   This program is distributed in the hope that
it will be useful, but WITHOUT ANY WARRANTY expressed or implied,
including the implied warranties of MERCHANTABILITY or FITNESS FOR
A PARTICULAR PURPOSE.  Under no circumstances are the authors or
contributors liable for any direct, indirect, incidental, special,
exemplary, or consequential damages.
```

```
Copyright (c) 1981-2000 The Regents of the University of California.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.
3. Neither the name of the University nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
SUCH DAMAGE.
```

```
The author of this software is David M. Gay.

Copyright (C) 1998-2001 by Lucent Technologies
All Rights Reserved

Permission to use, copy, modify, and distribute this software and
its documentation for any purpose and without fee is hereby
granted, provided that the above copyright notice appear in all
copies and that both that the copyright notice and this
permission notice and warranty disclaimer appear in supporting
documentation, and that the name of Lucent or any of its entities
not be used in advertising or publicity pertaining to
distribution of the software without specific, written prior
permission.

LUCENT DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE,
INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS.
IN NO EVENT SHALL LUCENT OR ANY OF ITS ENTITIES BE LIABLE FOR ANY
SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER
IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF
THIS SOFTWARE.
```

The complete `COPYING.NEWLIB` has further permissive notices for other
files in the collection. It ships with newlib, not in this repository.

## libgcc

GCC's libgcc is covered by the GCC Runtime Library Exception 3.1. That
exception lets a program compiled by GCC, including this one, be distributed
under its own license (MIT) together with libgcc.

## Disc bootstrap

The CDI's IP.BIN is produced by makeip, as bundled with mkdcdisc. makeip's
license is BSD 2-clause:

```
Copyright (C) 2000, 2001, 2002, 2019, 2020 The KOS Team and contributors.
All rights reserved.

This code was contributed to KallistiOS (KOS) by Andress Antonio Barajas
(BBHoodsta). It was originally made by Marcus Comstedt (zeldin). Some portions
of code were made by Andrew Kieschnick (ADK/Napalm). Heavily updated by
SiZiOUS. Bootstrap replacement (IP.TMPL) was made by Jacob Alberty (LiENUS).

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

mkdcdisc's own code is MIT, Copyright (C) 2022-2026 Simulant and contributors.
It is a build tool. This repository does not contain the mkdcdisc binary.

## Font

The 8x16 CP437 glyphs in `src/font_cp437.c` are Daniel Hepper's font8x8,
public domain, with each row drawn twice so the cell is 8 by 16. Bit 0 is
the leftmost pixel, which is how font8x8 is defined.

https://github.com/dhepper/font8x8

font8x8's own header says:

```
Author: Daniel Hepper <daniel@hepper.net>
License: Public Domain

Based on:
    Marcel Sondaar
    International Business Machines (public domain VGA fonts)
License: Public Domain
```

A few symbols that font8x8 does not include (infinity, a square root, and
similar) are small original bitmaps in `tools/gen_font.py`. Those bitmaps
are public domain as well.

## Sounds and logo

The startup chime and the connect tone are generated in `src/sound.c` from a
sine table written for this program. They are not recordings. They are not
taken from a modem, a game, or Sega.

The title logo is a wordmark drawn by this program: a cyan frame, the name
in the CP437 font above, and a yellow rule. It is not Sega's swirl or any
other Sega mark.

## Tests

`tests/fixture_bbs.py` and `tests/run_flycast.py` were written for this
project and are MIT, like the rest of the repository. They do not contain
Flycast's source. Flycast is a separate program you install yourself.
