#!/usr/bin/env bash
set -euo pipefail

repo="$(cd "$(dirname "$0")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

export PLAYSWITCH2_GAMES="$work/games"
export PLAYSWITCH2_DATA="$work/data"
id=0100AAAA00000000

mkdir -p "$PLAYSWITCH2_GAMES/roms" "$PLAYSWITCH2_GAMES/mods/$id/Patch/exefs" "$PLAYSWITCH2_DATA/config" "$work/live"
printf 'rom' > "$PLAYSWITCH2_GAMES/roms/Smoke Game [$id].nsp"
printf 'patch' > "$PLAYSWITCH2_GAMES/mods/$id/Patch/exefs/a.ips"
printf 'save' > "$work/live/data.bin"

printf '#!/bin/sh\nprintf "%%s\\n" "$@" > "%s/core-args.txt"\n' "$work" > "$work/core.sh"
chmod +x "$work/core.sh"
printf '{"core_executable":"%s/core.sh"}\n' "$work" > "$PLAYSWITCH2_DATA/config/playswitch2.json"

app() { dotnet run --project "$repo/src/Managed/PlaySwitch2.App" --no-build -- "$@"; }
expect() { grep -q -- "$1" <<< "$2" || { echo "missing '$1' in: $2" >&2; exit 1; }; }

expect "Smoke Game" "$(app list)"
expect "games=1" "$(app setup)"
expect "Patch" "$(app mods $id)"
expect "a=cross" "$(app buttons A Cross)"
expect "a=cross" "$(app buttons)"
expect "Disabled" "$(app update)"

exported="$(app export $id "$work/live")"
test -f "$exported/data.bin"

mkdir -p "$PLAYSWITCH2_GAMES/save-import/$id"
printf 'imported' > "$PLAYSWITCH2_GAMES/save-import/$id/data.bin"
expect "backed up" "$(app import $id "$work/live")"
test "$(cat "$work/live/data.bin")" = imported

expect "core finished" "$(app launch $id)"
expect "$id.ini" "$(cat "$work/core-args.txt")"
test -f "$PLAYSWITCH2_DATA/config/core/$id.ini"

echo "integration smoke test passed"
