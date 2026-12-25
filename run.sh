#!/usr/bin/env bash
set -u

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd) || exit 2
# 隔离构建的输入和日志，把完整用例留给 CLI。
make --no-print-directory -s -C "$root" build/graph_cli </dev/null >&2 || exit 2
exec "$root/build/graph_cli" "$@"
