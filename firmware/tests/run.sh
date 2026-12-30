#!/usr/bin/env bash
# Tests the parts that need no hardware, on this computer.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
${CC:-cc} -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc -o "$out/test" \
  tests/test.c src/{limits,buttons,power_fsm,led_limit,pdm,tas2780}.c -lm
"$out/test"
