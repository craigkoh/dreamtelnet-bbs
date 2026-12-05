# Contributing

The project home is https://github.com/craigkoh/dreamtelnet-bbs. That
repository is private until Craig publishes it. Bug reports and board
suggestions use the templates in `.github/ISSUE_TEMPLATE`, filed at
https://github.com/craigkoh/dreamtelnet-bbs/issues.

DreamTelnet BBS is a KallistiOS program. The build is `tools/build-sdk.sh`
and then `tools/build.sh`. Both expect Docker and the compiler image named
in those scripts. `make DREAMTELNET_MODEM=1` compiles the dial-up code,
which the 1.0.0 disc leaves out.

Please keep changes small and the screens readable on a television. A
controller and a keyboard should both be able to reach every menu.

Do not add passwords, personal information, or private network addresses.
A suggested board belongs in the phone-book discussion, with a host and
port that you have confirmed answers, and with no account details.
