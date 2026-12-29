#!/bin/bash
# SPDX-License-Identifier: MPL-2.0

cd "$(dirname "$0")" || exit 1
CORES=$(nproc)

####
echo "setup tool-chain"
####

# Respect a preloaded SDK or a toolchain selected through CONF_SDK.
if [[ -z "${SDKTARGETSYSROOT:-}" ]]; then
    export CONF_SDK="${CONF_SDK:-MX8}"
    if [[ "$CONF_SDK" == MX8 ]]; then
        . /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux || exit 1
    fi
fi
set -e

echo "     DEPLOY_PATH: $DEPLOY_PATH"
echo "SDKTARGETSYSROOT: $SDKTARGETSYSROOT"

####
echo "build extk"
####
if [ "$1" == "install" ]; then
    export RELEASE_BUILD=y
fi
make -j"$CORES" clean
if [ "$1" == "install" ]; then
    make -j"$CORES" install
else
    make -j"$CORES"
fi
