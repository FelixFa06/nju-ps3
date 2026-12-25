#!/usr/bin/env bash
set -euo pipefail
cli=${1:-build/graph_cli}
root=$PWD
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
count=0

fail() {
    printf '命令行测试失败  %s\n' "$*" >&2
    cat "$tmp/err" >&2
    exit 1
}

# 调用者通过标准输入传入用例。逐字节比较输出，包括行末换行。
expect() {
    local expected=$1
    shift
    "$cli" "$@" >"$tmp/out" 2>"$tmp/err" || fail "$@"
    [[ ! -s $tmp/err ]] || fail "$@"
    printf '%s' "$expected" | diff -u - "$tmp/out" || fail "$@"
    ((++count))
}

reject() {
    local status=0
    "$cli" "$@" >"$tmp/out" 2>"$tmp/err" || status=$?
    [[ $status == 1 && ! -s $tmp/out && -s $tmp/err ]] || fail "$@"
    ((++count))
}

"$cli" --list </dev/null >"$tmp/list"
"$cli" --help </dev/null | grep -- '--list' >/dev/null
while read -r command; do
    "$cli" "$command" --help </dev/null | grep -F -- "$command" >/dev/null
done <"$tmp/list"
for command in degrees has-self-loop has-parallel-edges is-simple; do
    grep -Fx "$command" "$tmp/list" >/dev/null
done

expect '' degrees <<< '0 0'
expect $'YES\n' is-simple <<< '0 0'
expect $'0 0\n1 0\n' degrees <<< '2 0'
expect $'NO\n' is-simple <examples/undirected.in
expect $'YES\n' has-parallel-edges <examples/undirected.in
expect $'YES\n' has-self-loop <examples/undirected.in
expect $'NO\n' has-parallel-edges --directed --weighted <examples/directed_weighted.in
expect $'YES\n' is-simple --directed <<< $'2 2\n0 1\n1 0'
expect $'NO\n' has-parallel-edges <<< $'1 1\n0 0'
expect $'YES\n' has-parallel-edges --weighted <<< $'2 2\n0 1 -9223372036854775808\n1 0 9223372036854775807'
printf ' 2\t1\r\n+0 1 0\r\n \t\n' >"$tmp/crlf"
expect $'0 1\n1 1\n' degrees --weighted <"$tmp/crlf"
printf '1 1\n0 0' >"$tmp/no-newline"
expect $'0 2\n' degrees <"$tmp/no-newline"

reject </dev/null
reject unknown </dev/null
reject degrees --unknown </dev/null
reject --help --list </dev/null
reject degrees --directed --directed </dev/null
reject degrees --weighted --weighted </dev/null
reject degrees --help --weighted </dev/null
reject degrees </dev/null
for input in '-1 0' '0 -1' '2' '1 0 0' '0 0x' '2147483648 0' '0 2147483648' \
    $'2 1\n' $'2 1\n\n0 1' $'2 1\n0' $'2 1\n0 1 2' $'2 1\n0+1' $'2 1\n0 2' \
    $'2 1\n-1 0' $'2 1\n0 1\n1 0' $'2 2\n0 1\n1 x' $'0 0\nextra'; do
    reject degrees <<< "$input"
done
for weight in '' '+-1' '1.5' '2 3' '9223372036854775808' '-9223372036854775809'; do
    reject degrees --weighted <<< $'1 1\n0 0 '"$weight"
done

# 从项目外运行脚本，确认构建不吞输入，脚本透传参数和退出码。
unset MAKEFLAGS MFLAGS
(
    cd "$tmp"
    "$root/run.sh" degrees <"$root/examples/undirected.in" >out 2>err
    diff -u "$root/examples/undirected.out" out
    "$root/run.sh" degrees --weighted --directed <"$root/examples/directed_weighted.in" >out 2>err
    diff -u "$root/examples/directed_weighted.out" out
    status=0
    "$root/run.sh" degrees <<< '0 -1' >out 2>err || status=$?
    [[ $status == 1 && ! -s out && -s err ]] || fail 'run.sh 输入错误'

    # 在临时目录模拟构建失败，不改动实际项目。
    cp "$root/run.sh" .
    printf 'build/graph_cli:\n\t@false\n' >Makefile
    status=0
    ./run.sh --list >out 2>err || status=$?
    [[ $status == 2 && ! -s out && -s err ]] || fail 'run.sh 构建失败'
)
printf '命令行测试通过，含帮助、%d 项输入输出检查和脚本验收\n' "$count"
