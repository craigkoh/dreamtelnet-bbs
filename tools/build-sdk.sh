#!/bin/sh
# Build the pinned KallistiOS tree used by this client.
#
# The compiler is the Docker image dreamcast-homebrew's CI pins
# (pcercuei/dreamcast-toolchain, digest below). KallistiOS itself is
# upstream commit 6b1248c plus the five patches in tools/kos/patches.
# Those patches were checked on 5 Dec 2026: all five still apply, and
# KallistiOS issues 1570 and 1571 (PPP shutdown and modem-only net_init)
# were still open, so the PPP patch is still required for DreamPi.
set -eu

ROOT="$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)"
IMAGE="pcercuei/dreamcast-toolchain@sha256:62ed5653ac1c71c7323942dda3f32033db56a4830625187681f5329f623e6c9f"
KOS_COMMIT="6b1248c4df60a31f1459c40576c02670a522f046"
SDK="${ROOT}/.sdk/kos"

if ! command -v docker >/dev/null 2>&1; then
    echo "Docker is required. The compiler image is ${IMAGE}" >&2
    exit 1
fi

if [ ! -d "${SDK}/.git" ]; then
    mkdir -p "${SDK}"
    git init "${SDK}"
    git -C "${SDK}" remote add origin https://github.com/KallistiOS/KallistiOS.git
fi
git -C "${SDK}" fetch --depth 1 origin "${KOS_COMMIT}"
git -C "${SDK}" checkout --detach FETCH_HEAD
# Re-apply onto a clean tree. git checkout --detach above resets tracked
# files; patches are untracked until applied.
git -C "${SDK}" checkout -- .
for patch in "${ROOT}/tools/kos/patches/"*.patch; do
    git -C "${SDK}" apply --check "${patch}"
    git -C "${SDK}" apply "${patch}"
    echo "applied ${patch##*/}"
done

docker pull "${IMAGE}"
docker run --rm -v "${SDK}:/kos" "${IMAGE}" sh -c '
    set -e
    git config --global --add safe.directory /kos
    cd /kos
    cp doc/environ.sh.sample environ.sh
    sed -i "s|^export KOS_BASE=.*|export KOS_BASE=\"/kos\"|" environ.sh
    sed -i "s|^export KOS_PORTS=.*|export KOS_PORTS=\"/kos/kos-ports\"|" environ.sh
    mkdir -p /kos/kos-ports/include
    export KOS_SUBARCH=pristine
    set +u
    . ./environ.sh
    make -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"
    echo KOS_BUILD_OK
'
echo "KallistiOS is ready in ${SDK}"
