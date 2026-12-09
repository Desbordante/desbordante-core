#!/usr/bin/env bash
set -euo pipefail

: "${VCPKG_ROOT:?Set VCPKG_ROOT to the CI vcpkg checkout path}"
repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
revision=$(awk -F '"' '$2 == "builtin-baseline" { print $4 }' "$repo_root/vcpkg.json")
if [[ ! "$revision" =~ ^[0-9a-f]{40}$ ]]; then
    echo 'vcpkg.json must pin a builtin baseline commit' >&2
    exit 1
fi

if [[ ! -d "$VCPKG_ROOT/.git" ]]; then
    git clone --no-checkout https://github.com/microsoft/vcpkg.git "$VCPKG_ROOT"
    git -C "$VCPKG_ROOT" checkout --detach "$revision"
fi
if [[ "$(git -C "$VCPKG_ROOT" rev-parse HEAD)" != "$revision" ]]; then
    echo "Expected vcpkg checkout at $revision: $VCPKG_ROOT" >&2
    exit 1
fi

"$VCPKG_ROOT/bootstrap-vcpkg.sh" -disableMetrics
