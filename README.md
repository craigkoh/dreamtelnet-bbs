# DreamTelnet BBS

[![Release](https://img.shields.io/github/v/release/craigkoh/dreamtelnet-bbs?display_name=tag)](https://github.com/craigkoh/dreamtelnet-bbs/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Dreamcast%20homebrew-1a6ed8)](https://github.com/craigkoh/dreamtelnet-bbs)

Call a bulletin board from the couch. DreamTelnet BBS is a free telnet
client for the Sega Dreamcast: 80 columns, 25 rows, CP437, in color, on
a television.

DreamTelnet BBS is an unofficial fan project. It is not affiliated with
or endorsed by Sega. Dreamcast is a trademark of Sega.

## Quick start

1. Download `dreamtelnet-bbs.cdi` from the [latest release](https://github.com/craigkoh/dreamtelnet-bbs/releases/latest).
2. Burn that file as a CD-R, copy it to a GDEMU or MODE, or open it in Flycast. The steps are below.
3. On the title screen, choose **Call**. That reaches the starred phone-book entry.

<p align="center">
  <img src="docs/screenshots/title.png" width="47%" alt="Title screen">
  <img src="docs/screenshots/menu.png" width="47%" alt="Main menu, Phone Book highlighted">
</p>
<p align="center">
  <img src="docs/screenshots/phone-book.png" width="47%" alt="Phone book">
  <img src="docs/screenshots/edit-entry.png" width="47%" alt="Editing a phone book entry">
</p>
<p align="center">
  <img src="docs/screenshots/settings.png" width="47%" alt="Settings">
  <img src="docs/screenshots/about.png" width="47%" alt="About">
</p>
<p align="center">
  <img src="docs/screenshots/live-login.png" width="70%" alt="A live call at the name prompt">
</p>
<p align="center">
  <img src="docs/screenshots/fixture-draw.gif" width="70%" alt="A local fixture drawing a call">
</p>

The still of the name prompt is a real call. The animation is a local
stand-in board, so it can be shared without tying up anybody's line.
Neither picture shows a network address.

## What you need

- A Dreamcast.
- A keyboard. The official Dreamcast keyboard works, and so does a USB
  keyboard on a USB4MAPLE adapter. The controller can move through every
  menu and hang up. With no keyboard, Y opens an on-screen keyboard
  during a call.
- A Broadband Adapter, a LAN adapter, or the built-in modem with a
  [DreamPi](https://github.com/kazade/dreampi). Auto uses Ethernet when
  the adapter is present and dials otherwise. Settings can force either.
- A way to boot homebrew: a CD-R, a GDEMU, a MODE, or Flycast.

## The disc

Download `dreamtelnet-bbs.cdi` and `dreamtelnet-bbs.elf` from the
[v1.1.0 release](https://github.com/craigkoh/dreamtelnet-bbs/releases/tag/v1.1.0).
The CDI is a self-booting image. The ELF is the same program, for Flycast
or dcload. Those release files are the ones to use. The repository does
not keep built binaries.

### CD-R

Burn `dreamtelnet-bbs.cdi` as a DiscJuggler image. ImgBurn on Windows does
this. The Dreamcast drive has to be able to read CD-Rs.

### GDEMU or MODE

Copy `dreamtelnet-bbs.cdi` into its own numbered folder on the SD card, for
example `02/dreamtelnet-bbs.cdi`. Current GDEMU firmware and MODE open a CDI
that sits alone in a folder. If a GDEMU only lists GDI images, convert the
CDI or burn a CD-R.

### Flycast

1. Load `dreamtelnet-bbs.cdi` or `dreamtelnet-bbs.elf` from the release.
2. Open the settings and choose the **Network** tab.
3. For an Ethernet call, turn on **Broadband Adapter Emulation**. For a
   modem call, turn that off so Flycast emulates the modem instead.
4. Leave DCNet off for an ordinary internet call. DCNet is a separate
   gaming network and is not required here.
5. Put a keyboard on controller port B if you want to type from the
   computer keyboard. Without one, Y opens the on-screen keyboard.

If a name does not resolve, the program tries the public resolver
1.1.1.1 once. You can also type an IP address in the phone book instead
of a name.

## Using it

The title screen is the main menu: **Call**, **Phone Book**, **Settings**,
and **About**. Up and Down move. A or Enter selects. Start leaves for the
Dreamcast menu. B or Esc goes back.

**Call** dials the entry marked with a star. That starts as The Windows
Source BBS.

**Phone Book** is your directory. Each line is a name, a host, and a port.
A note is kept on the entry and shown while you edit it.

- A or Enter calls the highlighted entry.
- X, or E, edits it.
- Y, or Delete, asks before it removes it.
- N adds an entry.
- B, or the left trigger, adds any built-in board that is missing.
- R, or the right trigger, asks before it restores the built-in list.
  Your settings stay.
- Start, or D, makes the highlighted entry the one Call uses.
- The list scrolls. The controller and the keyboard both move it.
- Controller B goes back. The letter B adds boards.

Edits are saved on a VMU in the controller when you leave the screen. A
book saved by version 1.0.0 is kept, including entries you added. The save
is the host, port, name, and note, plus the settings. It does not store a
password. Use "add built-in boards" to pick up boards added after you
first saved.

**Settings**

- Color changes the menus. Classic is a black background and is the
  default. Blue, Amber, and Green are the other choices. The picture a
  BBS draws keeps the normal ANSI colors.
- Local echo shows what you type on the Dreamcast as well. Leave it off
  when the service already echoes.
- Backspace can send the Backspace key or the Delete key. Backspace is
  the usual choice.
- On connect is how long the keyboard stays quiet after the call goes
  through. "Wait until they speak" is the default, and it suits most boards.
- Sound plays a short chime when the program starts and a short dialing
  tone on every call, Ethernet included. Both are generated by the
  program. Off silences both.
- Network is Auto, Broadband, or Modem. Auto uses a Broadband Adapter
  when one is plugged in, and otherwise dials. Modem with an adapter
  plugged in asks you to unplug it. The dial number comes from the
  console's ISP profile, or 555 when there is none. A DreamPi answers
  any number. The program does not store a dial-up login or password.

**About** says DreamTelnet BBS by Craig Kohler, names the Dreamcast IRC
work this is based on, and credits KallistiOS.

## During a call

What you type is sent as you press it. Enter sends a return. The arrow
keys, and the controller pad once the board has spoken, send the usual
direction sequence. Page Up, Page Down, and the left and right triggers
scroll locally and are not sent. F1 through F10 send function-key
sequences. Y opens the on-screen keyboard when no hardware keyboard is
plugged in.

Telnet option bytes are answered and are not drawn. The terminal reports
80 by 25 and ANSI when a board asks. One entry, The Windows Source, keeps
the older call behavior and does not answer telnet options.

F12, or Start, opens help. Help lists the keys and offers hang up. H or A
hangs up from that screen. B or Esc closes help and stays on the call.
When sound is on, a call plays the connect tone and stops it when the
service starts sending. A short board name is shown on the VMU screen
when it fits.

This build has not been tested on a real Dreamcast.

<img src="docs/screenshots/telnet-clean.png" width="70%" alt="A telnet banner with option bytes removed and a UTF-8 rule mapped to CP437">

## Phone book that ships with 1.1.0

The Windows Source is the default. Digicom is second and is always stored
as a hostname. The others answered a connection check on 5 December 2026,
and Digicom on 6 December 2026. The Windows Source was reached with the
client, not with a connect-and-close probe.

| Name | Host | Port | Note |
| --- | --- | --- | --- |
| The Windows Source BBS | bbs.windowssourcebbs.com | 2323 | ANSI BBS |
| Digicom BBS | bbs.digicombbs.com | 2323 | ANSI BBS |
| Star Wars | towel.blinkenlights.nl | 23 | ASCII movie |
| Telehack | telehack.com | 23 | Simulated ARPANET |
| Level 29 | bbs.fozztexx.com | 23 | Public BBS |
| Synchronet | bbs.synchro.net | 23 | BBS software demo |

## Building

`tools/build-sdk.sh` fetches KallistiOS and applies the patches in
`tools/kos/patches`. `tools/build.sh` makes the ELF and, when mkdcdisc is
available, the CDI. Both scripts expect Docker. See `CONTRIBUTING.md`.

The project home is [github.com/craigkoh/dreamtelnet-bbs](https://github.com/craigkoh/dreamtelnet-bbs).
The workflow in `.github/workflows/cdi.yml` builds the CDI and ELF and
attaches both to a release when a `v*` tag is pushed.

## Later

Not in version 1.1.0:

- File transfer.
- Auto-login and macros. The VMU save still does not store a password.

## More

- [CREDITS](CREDITS.md)
- [CHANGELOG](CHANGELOG.md)
- [CONTRIBUTING](CONTRIBUTING.md)
- [LICENSE](LICENSE)
- [Third-party licenses](THIRD_PARTY_LICENSES.md)
