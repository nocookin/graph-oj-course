#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
build="$root/.build"
compiler=${CXX:-g++}
mkdir -p -- "$build"

sources=("$root/src/graph_queries.cpp" "$root/src/general_matching.cpp" "$root/src/coloring_planarity.cpp")
flags=(-std=c++17 -O2 -Wall -Wextra -pedantic -I "$root/include")

"$compiler" "${flags[@]}" "${sources[@]}" "$root/tests/test_graph.cpp" -o "$build/test_graph"
"$compiler" "${flags[@]}" "${sources[@]}" "$root/examples/graph_cli.cpp" -o "$build/graph_cli"
"$build/test_graph"

"$build/graph_cli" dijkstra < "$root/examples/weighted.in" > "$build/weighted.actual"
diff -u -- "$root/examples/weighted.out" "$build/weighted.actual"
"$build/graph_cli" flow < "$root/examples/flow.in" > "$build/flow.actual"
diff -u -- "$root/examples/flow.out" "$build/flow.actual"

printf '%s\n' 'Both CLI examples passed.'
