# Compiler image pinned to the digest dreamcast-homebrew CI uses.
# KallistiOS is not baked in: tools/build-sdk.sh checks out commit 6b1248c
# and applies tools/kos/patches, then tools/build.sh compiles the client.
FROM pcercuei/dreamcast-toolchain@sha256:62ed5653ac1c71c7323942dda3f32033db56a4830625187681f5329f623e6c9f
