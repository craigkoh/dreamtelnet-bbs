# Contributing

The project home is https://github.com/craigkoh/dreamtelnet-bbs. Bug
reports and board suggestions use the templates in `.github/ISSUE_TEMPLATE`.
File an issue at https://github.com/craigkoh/dreamtelnet-bbs/issues.
Discussions are not enabled on this repository.

## Build

Both scripts expect Docker and the compiler image named in them.

1. `tools/build-sdk.sh` fetches the pinned KallistiOS commit and applies
   `tools/kos/patches`.
2. `tools/build.sh` compiles `dreamtelnet-bbs.elf`. If `mkdcdisc` is not
   already on your PATH or at `.sdk/mkdcdisc`, the script clones and builds
   it, then writes `dist/dreamtelnet-bbs.cdi` and copies the ELF beside it.
   `dist/` is a build output. Do not commit it.

The modem and `-lppp` are part of the default build.

## Host tests

No Dreamcast toolchain is required:

```sh
gcc -Wall -Wextra -Werror -o /tmp/test_term \
  tests/test_term.c src/term.c src/session.c src/telnet.c src/font_cp437.c -Isrc
/tmp/test_term

gcc -Wall -Wextra -Werror -o /tmp/test_book tests/test_book.c src/bookfmt.c -Isrc
/tmp/test_book
```

`tests/test_term.c` covers the ANSI parser, telnet replies, the Windows
Source compatibility entry, and UTF-8. `tests/test_book.c` covers the VMU
save migration.

## Flycast

`tests/run_flycast.py` is a maintainer script. It needs Docker, a local
Flycast binary, and Xvfb. It uses `.sdk/kos` from `tools/build-sdk.sh` and
plain `docker` (override the binary with `DOCKER`). Pass `--modem` to boot
with Flycast's modem emulation instead of the Broadband Adapter.

`tools/run-flycast.sh` boots a release ELF. Set `FLYCAST_MODEM=1` to turn
Broadband Adapter emulation off.

Do not connect to The Windows Source and hang up immediately. That board
has one line. Use the local fixture.

## Style

Keep changes small and the screens readable on a television. A controller
and a keyboard should both be able to reach every menu. Match the comment
voice already in the file you are editing.

Do not add passwords, personal information, or private network addresses.
A suggested board belongs in an issue, with a host and port that you have
confirmed answers, and with no account details.
