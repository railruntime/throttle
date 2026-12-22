#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
chip=${1:-esp32s3}
case "$chip" in
    esp32s3|esp32c3) ;;
    *) echo 'Expected esp32s3 or esp32c3' >&2; exit 2 ;;
esac
protocol=${RAILRUNTIME_PROTOCOL:-../protocol}
protocol=$(cd "$protocol" && pwd)
build="$PWD/build-$chip"
case ${2:-simulation} in
    simulation) ;;
    discovery|pairing|wireless) build="$build-$2"; cd "$2" ;;
    *) echo "Expected simulation, discovery, pairing or wireless" >&2; exit 2 ;;
esac
export IDF_COMPONENT_MANAGER=0
exec idf.py -B "$build" -D "SDKCONFIG=$build/sdkconfig" -D "IDF_TARGET=$chip" \
    -D "RAILRUNTIME_PROTOCOL=$protocol" build
