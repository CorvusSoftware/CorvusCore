#!/usr/bin/env bash
# CorvusCore - CorvusSoftware
# Copyright (C) 2026 CorvusSoftware
# SPDX-License-Identifier: AGPL-3.0-only
set -euo pipefail

# Build and test one core in a copy of the repository without the directories of
# the other cores: any dependency between cores stops compiling. Only files known
# to git are copied, with their current content, and the submodule directory whole.
usage="Usage: tools/check_core_independence.sh gb|gbc|gba"
system="${1:?$usage}"
case "$system" in
  gb) others=(cores/gbc cores/gba) ;;
  gbc) others=(cores/gb cores/gba) ;;
  gba) others=(cores/gb cores/gbc cores/shared) ;;
  *) echo "$usage" >&2; exit 2 ;;
esac

cd "$(dirname "${BASH_SOURCE[0]}")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/source"
git ls-files -z | tar -cf - --null -T - | tar -xf - -C "$work/source"
for directory in "${others[@]}"; do
  # A renamed directory must not turn this check into a plain build.
  test -d "$work/source/$directory" || { echo "Missing $directory" >&2; exit 1; }
  rm -rf "${work:?}/source/$directory"
done

cmake -S "$work/source" -B "$work/build" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DCORVUSCORE_BUILD_CORVUSAPI=ON "-DCORVUSCORE_SYSTEMS=$system"
cmake --build "$work/build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
ctest --test-dir "$work/build" --output-on-failure --no-tests=error
