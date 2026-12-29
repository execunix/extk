#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Resolve the build directory for launch and deployment scripts.
# Relative OUTDIR values follow the caller's working directory.
set -eu

case ${OUTDIR:-} in
    /*) printf '%s\n' "$OUTDIR" ;;
    '') root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
        case "${RELEASE_BUILD:-}:${BUILD_VARIANT:-}:${VARIANT:-}" in
            y:*|*:release:*|*:release) variant=rel ;;
            *) variant=dbg ;;
        esac
        printf '%s/out/%s\n' "$root" "$variant" ;;
    *) printf '%s/%s\n' "$PWD" "$OUTDIR" ;;
esac
