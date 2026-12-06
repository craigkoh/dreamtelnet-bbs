#!/bin/sh
# Build dreamtelnet-bbs.elf inside the toolchain image, then a self-booting CDI.
# Run tools/build-sdk.sh first. Extra make arguments are passed through,
# for example: tools/build.sh CFLAGS=-DBBS_CAPTURE
set -eu

ROOT="$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)"
IMAGE="pcercuei/dreamcast-toolchain@sha256:62ed5653ac1c71c7323942dda3f32033db56a4830625187681f5329f623e6c9f"
SDK="${KOS_SDK:-${ROOT}/.sdk/kos}"

if [ ! -f "${SDK}/environ.sh" ]; then
    echo "No KallistiOS environ.sh in ${SDK}. Run tools/build-sdk.sh first." >&2
    exit 1
fi

docker run --rm -v "${SDK}:/kos" -v "${ROOT}:/src" -w /src "${IMAGE}" sh -c '
    set -e
    export KOS_SUBARCH=pristine
    set +u
    . /kos/environ.sh
    make -C /src '"$*"'
    sh-elf-readelf -h /src/dreamtelnet-bbs.elf | grep -E "Class|Machine"
'

if ! command -v mkdcdisc >/dev/null 2>&1 && [ ! -x "${ROOT}/.sdk/mkdcdisc" ]; then
    echo "Building mkdcdisc..."
    git clone --depth 1 https://gitlab.com/simulant/mkdcdisc.git "${ROOT}/.sdk/mkdcdisc-src"
    CC=gcc CXX=g++ meson setup "${ROOT}/.sdk/mkdcdisc-src" "${ROOT}/.sdk/mkdcdisc-build"
    meson compile -C "${ROOT}/.sdk/mkdcdisc-build"
    cp "${ROOT}/.sdk/mkdcdisc-build/mkdcdisc" "${ROOT}/.sdk/mkdcdisc"
fi
MKDCDISC="${MKDCDISC:-${ROOT}/.sdk/mkdcdisc}"
command -v mkdcdisc >/dev/null 2>&1 && MKDCDISC="$(command -v mkdcdisc)"
mkdir -p "${ROOT}/dist"
cp "${ROOT}/dreamtelnet-bbs.elf" "${ROOT}/dist/dreamtelnet-bbs.elf"
"${MKDCDISC}" --quiet --allow-overwrite --disable-data-track-padding \
    --main-elf "${ROOT}/dreamtelnet-bbs.elf" --title "DreamTelnet BBS" \
    --author "Craig Kohler" --output "${ROOT}/dist/dreamtelnet-bbs.cdi"
echo "ELF: ${ROOT}/dist/dreamtelnet-bbs.elf"
echo "CDI: ${ROOT}/dist/dreamtelnet-bbs.cdi"
