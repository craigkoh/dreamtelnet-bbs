#!/bin/sh
# Boot the ELF in Flycast. FLYCAST_MODEM=1 uses modem emulation instead of
# the Broadband Adapter. FLYCAST_BIN overrides the binary. A keyboard on
# port B is the host keyboard.
set -eu
ROOT="$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)"
FLYCAST="${FLYCAST_BIN:-flycast}"
ELF="${1:-${ROOT}/dist/dreamtelnet-bbs.elf}"
VMU="${ROOT}/.sdk/vmu-blank"
BBA=yes
if [ "${FLYCAST_MODEM:-0}" = 1 ]; then
    BBA=no
fi
mkdir -p "$VMU"
i=0
for port in A B C D; do
    for unit in 1 2; do
        card="${VMU}/vmu_save_${port}${unit}.bin"
        if [ ! -f "$card" ]; then
            dd if=/dev/zero of="$card" bs=131072 count=1 status=none
        fi
    done
done
exec "$FLYCAST" \
    -config "network:EmulateBBA=${BBA},network:DCNet=no,input:device1=0,input:device2=5,input:maple_sdl_keyboard=1,config:Debug.SerialConsoleEnabled=yes,config:Dreamcast.VMUPath=${VMU},config:PerGameVmu=no,audio:backend=null" \
    "$ELF"
