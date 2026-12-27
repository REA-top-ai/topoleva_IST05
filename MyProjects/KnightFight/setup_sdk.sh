#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

if [[ -f sdk/source/CMakeLists.txt ]]; then
    echo "SDK уже находится в sdk/source/."
    exit 0
fi

workdir="$(mktemp -d)"
trap 'rm -rf "$workdir"' EXIT
if [[ $# -ge 1 ]]; then
    cp "$1" "$workdir/kf-sdk.zip"
else
    curl -fL --retry 2 https://knights-fight.ru/sdk/kf-sdk.zip -o "$workdir/kf-sdk.zip"
fi
unzip -q "$workdir/kf-sdk.zip" -d "$workdir/extracted"
sdk_cmake="$(find "$workdir/extracted" -type f -path '*/source/CMakeLists.txt' -print -quit)"
if [[ -z "$sdk_cmake" ]]; then
    echo "В архиве не найдена папка source." >&2
    exit 1
fi
root="$(dirname "$(dirname "$sdk_cmake")")"
mkdir -p sdk
cp -a "$root"/. sdk/
echo "SDK готов: sdk/source."
