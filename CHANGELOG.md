# Changelog

## 1.1.0 (Dec 6, 2026)

https://github.com/craigkoh/dreamtelnet-bbs/releases/tag/v1.1.0

- Telnet option negotiation. Option bytes are not drawn. The client answers
  echo, suppress-go-ahead, binary, terminal type ANSI, and a window of 80 by
  25, and refuses the rest. It does not send IAC NOP.
- Digicom BBS (`bbs.digicombbs.com` port 2323) is the second phone-book entry.
  The Windows Source stays the one Call uses.
- The phone book holds 32 entries. B or the left trigger adds any missing
  built-in board. R or the right trigger restores the built-in list and keeps
  settings. A book saved by 1.0.0 still loads.
- The built-in modem is in the disc. Auto uses Ethernet when a Broadband
  Adapter is present and dials a DreamPi otherwise. Settings can force either.
  The dial tone plays on every call, including Ethernet, while Sound is on.
- An on-screen keyboard, opened with Y when no hardware keyboard is plugged in.
- UTF-8 box drawing and symbols map to CP437. Zero-width probes are dropped.
  Raw CP437 art is unchanged.
- The controller pad sends arrow keys during a call. The triggers scroll.
  F1 through F10 send function keys. A short board name can show on the VMU.
- The Windows Source entry keeps its own call behavior. Other boards do not
  get that hang-up probe.

Not tested on a real Dreamcast.

## 1.0.0 (Dec 5, 2026)

https://github.com/craigkoh/dreamtelnet-bbs/releases/tag/v1.0.0

First release of DreamTelnet BBS as a general Dreamcast telnet client.

- Title screen, phone book, settings, and an about screen.
- Phone book saved on a VMU. The Windows Source BBS is the default, with a
  few other public services that answered on 5 December 2026.
- Calls can use a host name or an IP address. If the network's DNS server
  fails, the program tries 1.1.1.1 once.
- Classic black menus by default, with Blue, Amber, and Green as options.
  A BBS keeps the normal ANSI colors.
- Local echo, what Backspace sends, and how long to stay quiet after connecting.
- A generated startup chime and a short connect tone, with a sound toggle.
- Help during a call, instead of instructions for one particular board.
- Ethernet only. There is no on-screen keyboard, and the modem is not in
  this disc.

Not tested on a real Dreamcast.
