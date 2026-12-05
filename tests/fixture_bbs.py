#!/usr/bin/env python3
"""Tiny ANSI board for the Dreamcast client.

Speaks the same opening the live Windows Source board used on 5 Dec 2026:
ESC[!] and ESC[6n split across writes, then CP437 art, the EMSI inquiry,
and a name prompt. It is not the real BBS.
"""
import argparse
import socket
import threading
import time


PROBE_A = bytes([0x1B, 0x5B, 0x21, 0x0C, 0x0D])
PROBE_B = bytes([0x1B, 0x5B, 0x36])          # ESC[6
PROBE_C = bytes([0x6E, 0x0C])                # n FF
CPR = b"\x1b[24;80R"


def logo():
    def box_line(text):
        raw = text.encode("ascii")
        pad = 40 - len(raw)
        return bytes([0xBA]) + raw + b" " * pad + bytes([0xBA])

    top = bytes([0xC9]) + bytes([0xCD]) * 40 + bytes([0xBB])
    bottom = bytes([0xC8]) + bytes([0xCD]) * 40 + bytes([0xBC])
    lines = [
        b"\x1b[2J\x1b[1;1H\x1b[0;1;36m" + top,
        box_line("  The Windows Source BBS"),
        box_line("  Connect 31200   Node 1"),
        box_line(""),
        box_line("  ANSI on a Dreamcast"),
        box_line("  CP437 boxes, color, blink"),
        bottom,
        b"\x1b[0;5;33m* Guest login *\x1b[0m",
        b"\x1b[1;37;44mPlease enter your real name:\x1b[0m",
    ]
    # Repeat a shaded rule so the screen is large enough that a short
    # pause cannot be mistaken for the end of a real logo.
    shade = bytes([0xB0]) * 60
    lines.extend([b"\x1b[0;32m" + shade for _ in range(8)])
    body = b"\r\n".join(lines) + b"\r\n"
    return b"**EMSI_IRQ8E08\r\n" + body


def menu():
    return (
        b"\x1b[2J\x1b[H\x1b[1;36mThe Windows Source BBS - Forum Menu\x1b[0m\r\n"
        b"\x1b[1;33m[3]\x1b[0m Anime\r\n"
        b"\x1b[1;32m[G]\x1b[0m Goodbye\r\n"
    )


def goodbye():
    return b"\r\nLogoff. \x1b[1;37m<O>k to exit\x1b[0m\r\n"


def serve(conn, log, settle):
    conn.settimeout(0.2)
    received = bytearray()
    started = time.monotonic()
    sent_logo = False
    sent_menu = False
    sent_bye = False
    phase = "settle"

    def send(data):
        conn.sendall(data)
        log.append(f"tx {len(data)}")

    while time.monotonic() - started < 40:
        if phase == "settle" and time.monotonic() - started >= settle:
            if received:
                log.append(f"EARLY {received!r}")
            send(PROBE_A)
            time.sleep(0.05)
            send(PROBE_B)
            time.sleep(0.02)
            send(PROBE_C)
            send(logo())
            sent_logo = True
            phase = "talk"
        try:
            chunk = conn.recv(1024)
        except socket.timeout:
            continue
        if not chunk:
            log.append("closed")
            break
        received.extend(chunk)
        log.append(f"rx {chunk!r}")
        if CPR in received and "cpr" not in log:
            log.append("cpr")
        if b"\xff\xf1" in received:
            log.append("BAD-NOP")
        if not sent_menu and b"Guest\r" in received:
            send(menu())
            sent_menu = True
            log.append("menu")
        if sent_menu and not sent_bye and b"G" in received[received.find(b"Guest\r") + 6:]:
            send(goodbye())
            sent_bye = True
            log.append("bye")
        if sent_bye and b"O" in received[received.rfind(b"G") + 1:]:
            log.append("off")
            break
    if not sent_logo:
        log.append("no-logo")
    log.append(f"total-rx {len(received)}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=0)
    parser.add_argument("--settle", type=float, default=1.6)
    parser.add_argument("--ready", required=True)
    args = parser.parse_args()
    sock = socket.socket()
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((args.host, args.port))
    sock.listen(1)
    port = sock.getsockname()[1]
    open(args.ready, "w").write(f"{port}\n")
    sock.settimeout(30)
    log = []
    try:
        conn, _ = sock.accept()
    except socket.timeout:
        open(args.ready + ".log", "w").write("no connection\n")
        return 1
    try:
        serve(conn, log, args.settle)
    finally:
        conn.close()
        sock.close()
        open(args.ready + ".log", "w").write("\n".join(log) + "\n")
    bad = any(line.startswith("EARLY") or line == "BAD-NOP" or line == "no-logo" for line in log)
    return 1 if bad or "cpr" not in log else 0


if __name__ == "__main__":
    raise SystemExit(main())
