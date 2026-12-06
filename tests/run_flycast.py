#!/usr/bin/env python3
"""Boot a test ELF in Flycast against the local ANSI fixture, or once against the live board."""
import argparse
import os
import shutil
import socket
import subprocess
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = "pcercuei/dreamcast-toolchain@sha256:62ed5653ac1c71c7323942dda3f32033db56a4830625187681f5329f623e6c9f"
SLOTS = [f"{port}{unit}" for port in "ABCD" for unit in "12"]
FLAGS = ROOT / "src" / "bbs_flags.h"
RELEASE_FLAGS = '''#ifndef BBS_FLAGS_H
#define BBS_FLAGS_H
/* Release defaults live in main.c. A Flycast test may replace this file
   with BBS_HOST, BBS_PORT, BBS_CAPTURE and BBS_FIXTURE before building. */
#endif
'''


def lan_ip():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.connect(("192.0.2.1", 1))
        return sock.getsockname()[0]
    finally:
        sock.close()


def build(flags_text, dest):
    FLAGS.write_text(flags_text)
    sdk = ROOT / ".sdk" / "kos"
    docker = os.environ.get("DOCKER", "docker")
    try:
        subprocess.run([
            docker, "run", "--rm",
            "-v", f"{sdk}:/kos", "-v", f"{ROOT}:/src", "-w", "/src",
            IMAGE, "sh", "-c",
            "set -e; export KOS_SUBARCH=pristine; set +u; . /kos/environ.sh; rm -f /src/src/*.o; make -C /src all",
        ], check=True)
        shutil.copyfile(ROOT / "dreamtelnet-bbs.elf", dest)
    finally:
        FLAGS.write_text(RELEASE_FLAGS)


def blank_vmus(directory):
    directory.mkdir(parents=True, exist_ok=True)
    for slot in SLOTS:
        path = directory / f"vmu_save_{slot}.bin"
        if not path.exists():
            path.write_bytes(bytes(131072))


def shot(display, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(
        ["import", "-display", display, "-window", "root", str(path)],
        check=False, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def flycast_config(vmu, modem=False):
    bba = "no" if modem else "yes"
    return (
        f"network:EmulateBBA={bba},network:DCNet=no,"
        "input:device1=0,input:device2=5,input:maple_sdl_keyboard=1,"
        "config:Debug.SerialConsoleEnabled=yes,config:UploadCrashLogs=no,"
        f"config:Dreamcast.VMUPath={vmu},config:PerGameVmu=no,audio:backend=null"
    )


def run_elf(flycast, elf, work, seconds, needles, modem=False):
    display = ":95"
    vmus = work / "vmus"
    blank_vmus(vmus)
    serial = work / "flycast.log"
    shots = []
    xvfb = subprocess.Popen(
        ["Xvfb", display, "-screen", "0", "800x600x24", "-nolisten", "tcp"],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    env = os.environ.copy()
    env["DISPLAY"] = display
    env["LIBGL_ALWAYS_SOFTWARE"] = "1"
    time.sleep(0.4)
    with serial.open("w") as output:
        process = subprocess.Popen(
            [str(flycast), "-config", flycast_config(vmus, modem), str(elf)],
            cwd=work, env=env, stdout=output, stderr=subprocess.STDOUT)
        deadline = time.monotonic() + seconds
        seen = set()
        started = time.monotonic()
        next_frame = started + 1
        frame_n = 0
        try:
            while time.monotonic() < deadline:
                text = serial.read_text(errors="replace")
                now = time.monotonic()
                if now >= next_frame and frame_n < 25:
                    shot(display, work / f"frame-{frame_n:02d}.png")
                    frame_n += 1
                    next_frame = now + 1
                for name, marker in needles:
                    if marker in text and name not in seen:
                        time.sleep(0.4)
                        shot(display, work / f"{name}.png")
                        shots.append(work / f"{name}.png")
                        seen.add(name)
                if any(stop in text for stop in (
                        "dreamtelnet: STATE done", "dreamtelnet: clean shutdown",
                        "kernel panic", "Unhandled exception")):
                    time.sleep(0.4)
                    break
                if process.poll() is not None:
                    break
                time.sleep(0.3)
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=8)
                except subprocess.TimeoutExpired:
                    process.kill()
            xvfb.terminate()
    return serial.read_text(errors="replace"), shots


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=("fixture", "live", "tour"))
    parser.add_argument("--flycast", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--bbs-host", default="")
    parser.add_argument("--modem", action="store_true",
                        help="Emulate the modem instead of the Broadband Adapter")
    args = parser.parse_args()
    args.work.mkdir(parents=True, exist_ok=True)
    if args.mode == "tour":
        elf = args.work / "tour.elf"
        build("#ifndef BBS_FLAGS_H\n#define BBS_FLAGS_H\n#define BBS_TOUR 1\n#endif\n", elf)
        log, shots = run_elf(
            args.flycast, elf, args.work, 30,
            [("title", "STATE title"), ("menu", "STATE menu"),
             ("book", "STATE book"), ("edit", "STATE edit"),
             ("settings", "STATE settings"), ("about", "STATE about")],
            modem=args.modem)
        ok = "STATE tour-done" in log and "kernel panic" not in log
        print("TOUR", "PASS" if ok else "FAIL")
        for line in log.splitlines():
            if line.startswith("dreamtelnet:"):
                print(line)
        return 0 if ok else 1
    if args.mode == "fixture":
        host = lan_ip()
        elf = args.work / "fixture.elf"
        build(
            "#ifndef BBS_FLAGS_H\n#define BBS_FLAGS_H\n"
            "#define BBS_CAPTURE 1\n#define BBS_FIXTURE 1\n"
            f'#define BBS_HOST "{host}"\n#define BBS_PORT 23230\n#endif\n',
            elf)
        ready = args.work / "ready"
        server = subprocess.Popen(
            ["python3", str(ROOT / "tests" / "fixture_bbs.py"),
             "--host", "0.0.0.0", "--port", "23230", "--ready", str(ready)],
            cwd=args.work)
        for _ in range(50):
            if ready.exists():
                break
            time.sleep(0.1)
        try:
            log, shots = run_elf(
                args.flycast, elf, args.work, 70,
                [("login", "dreamtelnet: STATE logo"), ("menu", "dreamtelnet: STATE goodbye")])
        finally:
            server.wait(timeout=10)
        board = (ready.parent / "ready.log")
        # fixture writes ready.log beside the ready file
        board_log = Path(str(ready) + ".log").read_text() if Path(str(ready) + ".log").exists() else ""
        (args.work / "board.log").write_text(board_log)
        ok = ("cpr" in board_log and "off" in board_log and
              "EARLY" not in board_log and "BAD-NOP" not in board_log and
              "dreamtelnet: STATE logoff" in log and "kernel panic" not in log)
        print("FIXTURE", "PASS" if ok else "FAIL")
        print(board_log)
        return 0 if ok else 1
    if not args.bbs_host or "windowssource" in args.bbs_host.lower():
        print("Refusing a connect-and-close to The Windows Source.")
        return 2
    elf = args.work / "capture.elf"
    host_line = f'#define BBS_HOST "{args.bbs_host}"\n' if args.bbs_host else ""
    build("#ifndef BBS_FLAGS_H\n#define BBS_FLAGS_H\n#define BBS_CAPTURE 1\n"
          + host_line + "#endif\n", elf)
    log, shots = run_elf(
        args.flycast, elf, args.work, 45,
        [("login", "dreamtelnet: STATE logo")])
    (args.work / "live.log").write_text(log)
    ok = ("dreamtelnet: STATE logo" in log and "dreamtelnet: cpr sent" in log and
          "AT+NET1" not in log and "kernel panic" not in log and
          "dreamtelnet: STATE done" in log)
    print("LIVE", "PASS" if ok else "FAIL")
    for line in log.splitlines():
        if line.startswith("dreamtelnet:"):
            print(line)
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
