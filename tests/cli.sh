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
"$cli" --help </dev/null >"$tmp/help"
grep -- '--list' "$tmp/help" >/dev/null
"$cli" -h </dev/null | diff -u "$tmp/help" -
for group in core traversal connectivity matching shortest_paths mst flow graph_sets coloring planarity; do
    grep -F "($group)" "$tmp/help" >/dev/null
done
while read -r command; do
    "$cli" "$command" --help </dev/null >"$tmp/detail"
    "$cli" "$command" -h </dev/null | diff -u "$tmp/detail" -
    # 将示例作为参数和文件名读入，不执行帮助文本中的 shell 代码。
    read -r -a example < <(awk '$1 == "示例" { print }' "$tmp/detail")
    [[ ${example[1]} == ./run.sh && ${example[2]} == "$command" && ${example[-2]} == '<' ]] || fail "$command -h"
    "$cli" "${example[@]:2:${#example[@]}-4}" <"${example[-1]}" >"$tmp/out" 2>"$tmp/err" || fail "$command -h"
    [[ ! -s $tmp/err ]] || fail "$command -h"
    ((++count))
done <"$tmp/list"
for command in degrees has-self-loop has-parallel-edges is-simple blocks hungarian hopcroft-karp blossom \
    bellman-ford dag-sssp dijkstra floyd-warshall johnson \
    prim kruskal edmonds-johnson scc is-strongly-connected strong-orientation \
    ford-fulkerson edmonds-karp dinic min-cut \
    edge-connectivity vertex-connectivity flow-matching \
    edge-independent edge-cover edge-dominate vertex-independent vertex-cover vertex-dominate \
    dcec misra-gries vertex-coloring is-planar; do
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

# 长短参数共用校验。两种写法重复指定同一个参数也应拒绝。
expect $'YES\n' are-connected -t4 -s 0 <examples/traversal.in
expect $'4 0 1 2\n' bfs-path --source 4 -t2 <examples/traversal.in
expect $'0 0\n1 2\n2 -1\n3 -1\n4 INF\n' dag-sssp -wd -s0 <examples/shortest_paths.in
expect $'0 0\n1 3\n' dijkstra -d --weighted --source 0 <<< $'2 1\n0 1 3'
expect $'5\n0 1 3\n4 6\n' min-cut -dw -s 0 -t 5 <examples/flow.in
expect $'3\n3\n' dinic -d -w -s0 --target 1 <<< $'2 1\n0 1 3'
expect $'0\n\n' hierholzer -w --circuit <<< '1 0'
reject dinic -dw -s0 --sink 5 <examples/flow.in
reject dinic -dw -s0 -t5 --target 5 <examples/flow.in
reject are-connected -s0 --source 0 -t2 <examples/traversal.in
reject bfs-path -s0 -t <examples/traversal.in
reject bfs -s <examples/traversal.in
reject dijkstra -dws0 <<< '1 0'
reject bfs -s0x <<< '1 0'
reject bfs -s=0 <<< '1 0'
reject bfs -s-1 <examples/traversal.in
reject bfs -s0 -w <<< '1 0'
reject dfs -s0 -d <<< '1 0'
reject degrees -d --directed <<< '1 0'
reject degrees -wd -w <<< '1 0'
reject degrees -h -w <<< '1 0'
reject hierholzer -c <examples/circuit.in
reject vertex-dominate --textbook <examples/graph_sets.in
reject -l </dev/null
reject connected -s0 -t1 <examples/traversal.in
reject shortest-path -s0 -t1 <examples/traversal.in
reject dag-shortest-paths -dw -s0 <examples/shortest_paths.in
for flag in -dd -ww -x -dwX -ws; do
    reject dijkstra "$flag" -s0 <<< '1 0'
done

# 3-2 和 3-3 的命令。
expect $'0 4 1 2 3\n' dfs --source 0 <examples/traversal.in
expect $'0 4 1 2 3\n5\n' components <examples/traversal.in
expect '' components <<< '0 0'
expect $'NO\n' is-connected <examples/traversal.in
expect $'YES\n' are-connected --target 4 --source 0 <examples/traversal.in
expect $'NO\n' are-connected --source 5 --target 0 <examples/traversal.in
expect $'0\n' cut-vertices <examples/traversal.in
expect $'0\n' cut-edges <examples/traversal.in
expect $'\n' cut-edges <examples/undirected.in
expect $'\n' cut-vertices <<< '0 0'
expect $'0 0\n1 1\n2 2\n3 1\n4 1\n5 INF\n' bfs --source 0 <examples/traversal.in
expect $'4 0 1 2\n' bfs-path --source 4 --target 2 <examples/traversal.in
expect $'INF\n' bfs-path --source 0 --target 5 <examples/traversal.in
expect $'1\n' bfs-path --source 1 --target 1 <<< '2 0'
expect $'YES\n' is-tree --weighted <<< $'2 1\n1 0 -1'
expect $'NO\n' is-tree <<< '0 0'
expect $'YES\n' is-forest <<< '0 0'
expect $'NO\n' is-forest <examples/undirected.in
expect $'YES\n' is-bipartite <examples/traversal.in
expect $'0 2 5\n1 3 4\n' bipartition <examples/traversal.in
expect $'\n\n' bipartition <<< '0 0'
expect $'NO_SOLUTION\n' bipartition <examples/undirected.in
expect $'NO\n' is-bipartite <<< $'4 3\n1 2\n2 3\n3 1'
expect $'YES\n' has-euler-trail <examples/traversal.in
expect $'NO\n' has-euler-circuit <examples/traversal.in
expect $'YES\n' has-euler-circuit <examples/circuit.in

# 多解时按原边号验证每一步，不限定欧拉迹的起点、方向或边序。
check_trail() {
    local file=$1
    shift
    "$cli" "$@" <"$file" >"$tmp/out" 2>"$tmp/err" || fail "$@"
    [[ ! -s $tmp/err ]] || fail "$@"
    awk '
        NR == FNR && FNR == 1 { m=$2; next }
        NR == FNR { a[FNR-2]=$1; b[FNR-2]=$2; next }
        FNR == 1 {
            if (NF != m+1) exit 1
            for (i=1; i<=NF; ++i) v[i]=$i
        }
        FNR == 2 {
            if (NF != m) exit 1
            for (i=1; i<=m; ++i) {
                e=$i
                if (!(e in a) || used[e]++) exit 1
                if (!(a[e]==v[i] && b[e]==v[i+1]) && !(b[e]==v[i] && a[e]==v[i+1])) exit 1
            }
        }
        END { if (FNR != 2) exit 1 }
    ' "$file" "$tmp/out" || fail "$@"
    ((++count))
}

for method in fleury hierholzer; do
    check_trail examples/traversal.in "$method"
    check_trail examples/circuit.in "$method" --circuit
    expect $'0\n\n' "$method" --circuit <<< '3 0'
    expect $'NO_SOLUTION\n' "$method" <<< '0 0'
    expect $'NO_SOLUTION\n' "$method" --circuit <examples/traversal.in
    expect $'NO_SOLUTION\n' "$method" <<< $'2 2\n0 0\n1 1'
    reject "$method" --circuit --circuit <examples/traversal.in
done

reject dfs --source 0 <<< '0 0'
reject dfs --source -1 <examples/traversal.in
reject bfs --source 6 <examples/traversal.in
reject bfs --source 1a <examples/traversal.in
reject bfs --source 0 --source 1 <examples/traversal.in
reject bfs --source <examples/traversal.in
reject bfs --weighted --source 0 <<< $'2 1\n0 1 1'
reject bfs --source 0 --target 1 <examples/traversal.in
reject bfs-path --source 0 --target 7 <examples/traversal.in
reject bfs-path --source 0 <examples/traversal.in
reject are-connected --target 0 <examples/traversal.in
reject are-connected --source 1 --target 2147483648 <examples/traversal.in
reject components --directed <examples/traversal.in
reject is-tree --weighted --weighted <<< '1 0'
reject cut-edges --circuit <examples/traversal.in

# 3-4 连通度。孤立点没有边，自环出现在已完成的分支之后也不能输出部分结果。
expect '' blocks <<< '0 0'
expect $'1 0 0\n1 1 0\n' blocks <<< '2 0'
expect $'2 1 0 2 1 0\n' blocks --weighted <<< $'2 2\n0 1 -1\n1 0 0'
expect $'2 0 1 1 0\n2 0 2 1 1\n' blocks <<< $'3 2\n0 1\n0 2'
reject blocks --directed <examples/blocks.in
reject blocks --source 0 <examples/blocks.in
reject blocks <<< $'3 2\n0 1\n2 2'

# 3-5 匹配。按原边号检查匹配数和端点互异，不要求各算法选中相同的边。
check_matching() {
    local file=$1 best=$2 method=$3
    "$cli" "$method" <"$file" >"$tmp/out" 2>"$tmp/err" || fail "$method"
    [[ ! -s $tmp/err ]] || fail "$method"
    awk -v best="$best" '
        NR == FNR && FNR == 1 { next }
        NR == FNR { a[FNR-2]=$1; b[FNR-2]=$2; next }
        FNR == 1 { if (NF != 1 || $1 != best) exit 1 }
        FNR == 2 {
            if (NF != best) exit 1
            for (i=1; i<=NF; ++i) {
                e=$i
                if (!(e in a) || used[a[e]]++ || used[b[e]]++) exit 1
            }
        }
        END { if (FNR != 2) exit 1 }
    ' "$file" "$tmp/out" || fail "$method"
    ((++count))
}

for method in hungarian hopcroft-karp flow-matching blossom; do
    check_matching examples/matching.in 3 "$method"
    expect $'0\n\n' "$method" <<< '0 0'
    expect $'0\n\n' "$method" <<< '3 0'
    expect $'2\n1 2\n' "$method" --weighted <<< $'4 3\n0 2 99\n0 3 -1\n1 2 -1'
    reject "$method" --directed <examples/matching.in
    reject "$method" <examples/undirected.in
done
reject flow-matching <examples/blossom.in
reject hungarian <examples/blossom.in
reject hopcroft-karp <examples/blossom.in
check_matching examples/blossom.in 6 blossom

# 3-6 单源最短路。允许参数换序，负圈判定范围限于源点可达的部分。
for method in bellman-ford dag-sssp; do
    expect $'0 0\n1 2\n2 -1\n3 -1\n4 INF\n' "$method" --directed --source 0 --weighted <examples/shortest_paths.in
done
expect $'0 0\n1 2\n2 2\n' dijkstra --source 0 --weighted <<< $'3 3\n0 2 5\n0 1 2\n1 2 0'
expect $'0 INF\n1 INF\n2 INF\n3 0\n' bellman-ford --directed --weighted --source 3 <examples/directed_weighted.in
expect $'NEGATIVE_CYCLE\n' bellman-ford --source 2 --weighted --directed <examples/directed_weighted.in
expect $'NEGATIVE_CYCLE\n' bellman-ford --weighted --source 0 <<< $'2 1\n0 1 -2'
for method in bellman-ford dag-sssp dijkstra; do
    expect $'0 INF\n1 0\n2 1\n' "$method" --directed --source 1 <<< $'3 2\n0 1\n1 2'
    reject "$method" --directed <<< '1 0'
    reject "$method" --source 0 --directed --source 0 <<< '1 0'
    reject "$method" --directed --source 0 <<< '0 0'
    reject "$method" --directed --source 0a <<< '1 0'
done
reject dijkstra --source 0 --directed --weighted <examples/shortest_paths.in
reject dag-sssp --source 0 <<< '2 0'
reject dag-sssp --source 0 --directed <<< $'2 1\n1 1'

# 3-7 多源最短路。任意分支的负圈都应报告，零图输出零行。
for method in floyd-warshall johnson; do
    expect '' "$method" <<< '0 0'
    expect $'0 1\n1 0\n' "$method" <<< $'2 1\n1 0'
    expect "$(cat examples/shortest_paths.out)"$'\n' "$method" --weighted --directed <examples/shortest_paths.in
    expect $'NEGATIVE_CYCLE\n' "$method" --weighted --directed <examples/directed_weighted.in
    reject "$method" --source 0 <<< '1 0'
done

# 距离越界时不得打印部分结果，区别于非法输入和负圈。
for method in bellman-ford dag-sssp dijkstra floyd-warshall johnson; do
    args=(--directed --weighted)
    if [[ $method != floyd-warshall && $method != johnson ]]; then args+=(--source 0); fi
    status=0
    "$cli" "$method" "${args[@]}" <<< $'3 2\n0 1 9223372036854775807\n1 2 1' >"$tmp/out" 2>"$tmp/err" || status=$?
    [[ $status == 2 && ! -s $tmp/out && -s $tmp/err ]] || fail "$method 距离溢出"
    ((++count))
done

# 3-8 允许多解，按原边号核对树的连通性、邮递路线的闭合和覆盖，以及最优值。
for method in prim kruskal; do
    "$cli" "$method" --weighted <examples/mst.in >"$tmp/out" 2>"$tmp/err" || fail "$method"
    [[ ! -s $tmp/err ]] || fail "$method"
    awk '
        NR == FNR && FNR == 1 { n=$1; for(i=0;i<n;i++) c[i]=i; next }
        NR == FNR { a[FNR-2]=$1; b[FNR-2]=$2; w[FNR-2]=$3; next }
        FNR == 1 { if (NF != 1 || $1 != 24) exit 1 }
        FNR == 2 {
            if (NF != n-1) exit 1
            for(i=1;i<=NF;i++) {
                e=$i; x=c[a[e]]; y=c[b[e]]
                if (!(e in w) || x==y) exit 1
                for(j=0;j<n;j++) if(c[j]==y) c[j]=x
                sum+=w[e]
            }
        }
        END { if (FNR != 2 || sum != 24) exit 1 }
    ' examples/mst.in "$tmp/out" || fail "$method"
    ((++count))
    expect $'NO_SOLUTION\n' "$method" <<< '0 0'
    expect $'NO_SOLUTION\n' "$method" <<< '3 0'
    expect $'0\n\n' "$method" <<< '1 0'
    expect $'-3\n1\n' "$method" --weighted <<< $'2 3\n0 1 8\n1 0 -3\n1 1 -4'
    reject "$method" --directed <<< '1 0'
done

"$cli" edmonds-johnson --weighted <examples/postman.in >"$tmp/out" 2>"$tmp/err" || fail postman
[[ ! -s $tmp/err ]] || fail postman
awk '
    NR == FNR && FNR == 1 { m=$2; next }
    NR == FNR { a[FNR-2]=$1; b[FNR-2]=$2; w[FNR-2]=$3; next }
    FNR == 1 { if (NF!=1 || $1!=40) exit 1 }
    FNR == 2 { n=NF; if($1!=$NF) exit 1; for(i=1;i<=NF;i++) v[i]=$i }
    FNR == 3 {
        if (NF!=n-1) exit 1
        for(i=1;i<=NF;i++) {
            e=$i
            if (!(e in w)) exit 1
            if (!((a[e]==v[i] && b[e]==v[i+1]) || (a[e]==v[i+1] && b[e]==v[i]))) exit 1
            used[e]=1; sum+=w[e]
        }
    }
    END { if(FNR!=3 || sum!=40 || length(used)!=m) exit 1 }
' examples/postman.in "$tmp/out" || fail postman
((++count))
expect $'0\n0\n\n' edmonds-johnson <<< '2 0'
expect $'NO_SOLUTION\n' edmonds-johnson <<< '0 0'
expect $'NO_SOLUTION\n' edmonds-johnson <<< $'4 2\n0 1\n2 3'
reject edmonds-johnson --weighted <<< $'2 1\n0 1 -1'
reject edmonds-johnson --directed <<< '2 0'
for method in prim kruskal edmonds-johnson; do
    status=0
    "$cli" "$method" --weighted <<< $'3 2\n0 1 9223372036854775807\n1 2 1' >"$tmp/out" 2>"$tmp/err" || status=$?
    [[ $status == 2 && ! -s $tmp/out && -s $tmp/err ]] || fail "$method 权和溢出"
    ((++count))
done

# 3-9 分支按出栈次序输出。定向后的完整边表应能直接交给有向图命令。
expect $'4\n3 1 0\n2\n' scc --directed <examples/scc.in
expect $'NO\n' is-strongly-connected --directed <examples/scc.in
expect '' scc --directed <<< '0 0'
expect $'NO\n' is-strongly-connected --directed <<< '0 0'
expect $'YES\n' is-strongly-connected --directed <<< '1 0'
expect $'NO_SOLUTION\n' strong-orientation <<< '0 0'
expect $'NO_SOLUTION\n' strong-orientation <<< $'3 2\n0 1\n1 2'
expect $'1 0\n' strong-orientation <<< '1 0'
reject scc <examples/scc.in
reject is-strongly-connected <<< '1 0'
reject strong-orientation --directed <examples/orientation.in
"$cli" strong-orientation <examples/orientation.in >"$tmp/directed"
expect $'YES\n' is-strongly-connected --directed <"$tmp/directed"
"$cli" strong-orientation --weighted <<< $'2 2\n0 1 7\n0 1 -3' >"$tmp/directed"
expect $'YES\n' is-strongly-connected --weighted --directed <"$tmp/directed"
[[ $(cut -d ' ' -f 3 "$tmp/directed" | tail -2) == $'7\n-3' ]] || fail '定向保留原边权'

# 3-10 最大流及归约。输油网络按容量、守恒和最优值验收。
flow_flags=(--source 0 --directed --target 5 --weighted)
for method in ford-fulkerson edmonds-karp dinic; do
    "$cli" "$method" "${flow_flags[@]}" <examples/flow.in >"$tmp/out" 2>"$tmp/err" || fail "$method"
    [[ ! -s $tmp/err ]] || fail "$method"
    awk '
        NR == FNR && FNR == 1 { n=$1; m=$2; next }
        NR == FNR { u[FNR-1]=$1; v[FNR-1]=$2; c[FNR-1]=$3; next }
        FNR == 1 { if (NF != 1 || $1 != 5) exit 1 }
        FNR == 2 {
            if (NF != m) exit 1
            for (i=1; i<=m; ++i) {
                if ($i !~ /^[0-9]+$/ || $i > c[i]) exit 1
                net[u[i]] += $i; net[v[i]] -= $i
            }
            if (net[0] != 5 || net[5] != -5) exit 1
            for (i=1; i<5; ++i) if (net[i] != 0) exit 1
        }
        END { if (FNR != 2) exit 1 }
    ' examples/flow.in "$tmp/out" || fail "$method"
    ((++count))
    expect $'0\n\n' "$method" "${flow_flags[@]}" <<< '6 0'
    expect $'5\n0 2 3 0\n' "$method" "${flow_flags[@]}" <<< $'6 4\n0 0 8\n0 5 2\n0 5 3\n5 0 7'
    reject "$method" "${flow_flags[@]}" <<< $'6 1\n0 5 -1'
    reject "$method" "${flow_flags[@]}" <<< '5 0'
    reject "$method" "${flow_flags[@]}" --target 1 <examples/flow.in
    reject "$method" --source 0 --directed --weighted <examples/flow.in
    reject "$method" --target 5 --directed --weighted <examples/flow.in
    reject "$method" --source 1 --target 1 --directed --weighted <examples/flow.in
    reject "$method" --source 0 --target 5 --weighted <examples/flow.in
    reject "$method" --source 0 --target 5 --directed <examples/flow.in
    status=0
    "$cli" "$method" "${flow_flags[@]}" >"$tmp/out" 2>"$tmp/err" \
        <<< $'6 2\n0 5 9223372036854775807\n0 5 1' || status=$?
    [[ $status == 2 && ! -s $tmp/out && -s $tmp/err ]] || fail "$method 流值溢出"
    ((++count))
done
expect $'5\n0 1 3\n4 6\n' min-cut "${flow_flags[@]}" <examples/flow.in
expect $'0\n0\n0\n' min-cut "${flow_flags[@]}" <<< $'6 1\n0 5 0'
expect $'0\n0\n\n' min-cut "${flow_flags[@]}" <<< '6 0'
expect $'2\n' edge-connectivity <examples/connectivity.in
expect $'1\n' vertex-connectivity <examples/connectivity.in
for method in edge-connectivity vertex-connectivity; do
    expect $'0\n' "$method" <<< '0 0'
    expect $'2\n' "$method" --weighted <<< $'3 3\n0 1 -1\n1 2 0\n2 0 2'
    reject "$method" --directed <examples/connectivity.in
done

# 3-11 简单图的六个集合问题。四点路径只有一个最大匹配和一个最小边覆盖。
for method in edge-independent edge-cover edge-dominate vertex-independent vertex-cover vertex-dominate; do
    expect $'0\n\n' "$method" <<< '0 0'
    reject "$method" --directed <examples/graph_sets.in
    reject "$method" <<< $'1 1\n0 0'
    reject "$method" <<< $'2 2\n0 1\n1 0'
    reject "$method" --weighted --weighted <<< '0 0'
done
path_input=$'4 3\n1 2 100\n0 1 -3\n2 3 0'
expect $'2\n1 2\n' edge-independent --weighted <<< "$path_input"
expect $'2\n1 2\n' edge-cover --weighted <<< "$path_input"
expect $'1\n0\n' edge-dominate --weighted <<< "$path_input"
expect $'2\n0 2\n' vertex-independent --weighted <<< "$path_input"
expect $'2\n1 2\n' vertex-cover --weighted <<< "$path_input"
expect $'2\n1 2\n' vertex-dominate --weighted <<< "$path_input"
expect $'NO_SOLUTION\n' edge-cover <<< $'3 1\n0 1'
expect $'0\n\n' edge-dominate <<< '3 0'
expect $'0\n\n' vertex-cover <<< '3 0'
expect $'3\n0 1 2\n' vertex-independent <<< '3 0'
expect $'3\n0 1 2\n' vertex-dominate <<< '3 0'
check_matching examples/graph_sets.in 5 edge-independent
# 近似算法按输入边序、最小顶点编号破同分，输出顺序固定。
expect $'4\n0 3 7 12\n' edge-dominate <examples/graph_sets.in
expect $'5\n8 9 10 0 3\n' vertex-independent <examples/graph_sets.in
expect $'8\n0 1 2 3 4 5 6 7\n' vertex-cover <examples/graph_sets.in
expect $'3\n7 2 6\n' vertex-dominate <examples/graph_sets.in

# 3-12 和 3-13。多解按端点和原边号核验，无需约定颜色排列。
for method in dcec misra-gries vertex-coloring is-planar; do
    reject "$method" --directed <<< '0 0'
    reject "$method" <<< $'1 1\n0 0'
    reject "$method" <<< $'2 2\n0 1\n1 0'
    reject "$method" --weighted --weighted <<< '0 0'
done
for method in dcec misra-gries vertex-coloring; do
    expect $'0\n\n' "$method" <<< '0 0'
    file=examples/coloring.in
    if [[ $method == dcec ]]; then file=examples/bipartite_coloring.in; fi
    "$cli" "$method" <"$file" >"$tmp/out" 2>"$tmp/err" || fail "$method"
    [[ ! -s $tmp/err ]] || fail "$method"
    awk -v method="$method" '
        NR == FNR && FNR == 1 { n=$1; m=$2; next }
        NR == FNR { a[FNR-1]=$1; b[FNR-1]=$2; next }
        FNR == 1 { if (NF != 1 || $1 != 3) exit 1 }
        FNR == 2 {
            if (NF != (method == "vertex-coloring" ? n : m)) exit 1
            for (i=1; i<=NF; ++i) if ($i !~ /^[123]$/) exit 1
            for (i=1; i<=m; ++i) {
                if (method == "vertex-coloring") {
                    if ($(a[i]+1) == $(b[i]+1)) exit 1
                } else if (seen[a[i],$i]++ || seen[b[i],$i]++) exit 1
            }
        }
        END { if (FNR != 2) exit 1 }
    ' "$file" "$tmp/out" || fail "$method"
    ((++count))
done
for method in dcec misra-gries; do
    expect $'0\n\n' "$method" <<< '3 0'
    expect $'1\n1 1\n' "$method" --weighted <<< $'4 2\n2 0 -5\n1 3 0'
done
reject dcec <examples/coloring.in
expect $'1\n1 1 1\n' vertex-coloring <<< '3 0'
expect $'2\n2 1 2\n' vertex-coloring --weighted <<< $'3 2\n0 1 -2\n1 2 0'
expect $'YES\n' is-planar <<< '0 0'
expect $'YES\n' is-planar --weighted <<< "$path_input"
expect $'YES\n' is-planar <examples/planarity.in
expect $'NO\n' is-planar <examples/bipartite_coloring.in

# 从项目外运行脚本，确认构建不吞输入，脚本透传参数和退出码。
unset MAKEFLAGS MFLAGS
(
    cd "$tmp"
    "$root/run.sh" degrees <"$root/examples/undirected.in" >out 2>err
    diff -u "$root/examples/undirected.out" out
    "$root/run.sh" degrees --weighted --directed <"$root/examples/directed_weighted.in" >out 2>err
    diff -u "$root/examples/directed_weighted.out" out
    "$root/run.sh" bfs --source 0 <"$root/examples/traversal.in" >out 2>err
    diff -u "$root/examples/traversal_bfs.out" out
    "$root/run.sh" blocks <"$root/examples/blocks.in" >out 2>err
    diff -u "$root/examples/blocks.out" out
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
