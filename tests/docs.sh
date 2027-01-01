#!/usr/bin/env bash
set -euo pipefail
cli=${1:-build/graph_cli}
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT

# 首页每条命令占一行，顺序与 CLI 分组相同。忽略选项表和目录表。
"$cli" --list >"$tmp/commands"
awk -F '`' '/^\| `[a-z][a-z-]*[ `]/ { split($2, args, " "); print args[1] }' README.md >"$tmp/index"
diff -u "$tmp/commands" "$tmp/index"

# 算法手册至少演示每个命令一次。只读取命令名，不执行 Markdown 中的代码。
awk '{
    for (i = 1; i < NF; ++i)
        if ($i == "./run.sh" && $(i+1) ~ /^[a-z]/) print $(i+1)
}' docs/algorithms/*.md | sort -u >"$tmp/examples"
sort "$tmp/commands" | diff -u - "$tmp/examples"

# 检查仓库内的相对链接和中文标题锚点，不访问外网。
awk '{
    while (match($0, /\]\([^)]+\)/)) {
        ref = substr($0, RSTART + 2, RLENGTH - 3)
        if (ref !~ /^https?:/) print FILENAME, FNR, ref
        $0 = substr($0, RSTART + RLENGTH)
    }
}' README.md docs/*.md docs/algorithms/*.md >"$tmp/links"
while read -r file line ref; do
    path=${ref%%#*}
    if [[ -z $path ]]; then
        path=$file
    elif [[ $file == */* ]]; then
        path=${file%/*}/$path
    fi
    if [[ ! -e $path ]]; then
        echo "$file:$line 无效链接 $ref" >&2
        exit 1
    fi
    if [[ $ref == *'#'* ]]; then
        anchor=${ref#*#}
        awk '/^#+ / { sub(/^#+ /, ""); gsub(/ /, "-"); print tolower($0) }' "$path" |
            grep -Fx -- "$anchor" >/dev/null || { echo "$file:$line 无效锚点 $ref" >&2; exit 1; }
    fi
done <"$tmp/links"
printf '文档测试通过，覆盖 %d 条命令和 %d 个本地链接\n' "$(wc -l <"$tmp/commands")" "$(wc -l <"$tmp/links")"
