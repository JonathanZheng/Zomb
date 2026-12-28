#!/bin/sh
# Portable logic and geometry checks. Builds stay outside the project.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/zomb-tests.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
src=Source/Zomb/Private

compile() {
    name=$1
    shift
    "${CXX:-c++}" -std=c++20 -fno-rtti -fno-exceptions -Wall -Wextra -Wpedantic \
        -Wconversion -Wshadow -Werror -I"$src" "$@" -o "$out/$name"
    "$out/$name"
}

compile encounter Tests/EncounterTests.cpp "$src/Encounter.cpp" "$@"
compile siege Tests/SiegeTests.cpp "$src/Encounter.cpp" "$@"
compile layout Tests/LayoutTests.cpp "$src/CathedralLayout.cpp" "$@"
compile drill Tests/DrillTests.cpp "$src/CathedralLayout.cpp" "$src/Encounter.cpp" "$src/Pursuit.cpp" "$@"
compile minimap Tests/MiniMapTests.cpp "$src/CathedralLayout.cpp" "$@"
