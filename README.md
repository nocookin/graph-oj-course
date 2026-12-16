# 问题求解 3 · 图算法大作业

这是一个 C++17 图算法库。我把平时 OJ 题解里的建图和算法整理到了同一个 `Graph` 接口里。比如读完一张带权图，可以先查最短距离，再求生成树。做最大流时，算法使用自己的剩余网络，下一次查询仍从原容量开始。

## 快速运行

Linux 或 macOS 需要 Bash 和一个支持 C++17 的编译器。在仓库根目录运行下面的命令。

```bash
bash scripts/test.sh
```

脚本默认用 `g++`。机器上使用 Clang 时，可以运行 `CXX=clang++ bash scripts/test.sh`。

Windows 可以用 PowerShell 和 MinGW-w64。确认 `g++ --version` 能正常运行后，执行下面的命令。

```powershell
pwsh -File ./scripts/test.ps1
```

如果编译器没有加到 `PATH`，可以用 `-Compiler` 指定可执行文件的完整路径。`-CompilerFlags` 接收需要额外传给编译器的参数。

两份脚本编译同一套 C++ 源码，运行类接口测试和两组命令行输入输出样例。成功时会看到以下两行，编译、程序运行或结果比对失败时会返回非零状态。

```text
All Graph API tests passed.
Both CLI examples passed.
```

生成的程序放在 `.build/`。需要逐条人工执行时，可以用下面这组命令。

```bash
mkdir -p .build
g++ -std=c++17 -O2 -I include src/*.cpp examples/graph_cli.cpp -o .build/graph_cli
.build/graph_cli dijkstra < examples/weighted.in
.build/graph_cli flow < examples/flow.in
```

## 用类建图和调用算法

`Graph(n, directed)` 创建一张有 `n` 个点的图。顶点编号是 `1..n`，`directed` 默认为 `false`。`add_edge(u, v, w)` 加一条边，省略 `w` 时取 `1`。

```cpp
#include "graph/graph.hpp"
#include <iostream>

int main(){
    graph_oj::Graph g(4);
    g.add_edge(1,2,3);
    g.add_edge(2,3,2);
    g.add_edge(1,3,8);

    auto dist = g.dijkstra(1);
    std::cout << dist[3] << '\n';
    if(dist[4] == graph_oj::INF) std::cout << "unreachable\n";

    auto cuts = g.find_cuts_and_bridges();
    std::cout << cuts.first.size() << '\n';
}
```

这段代码依次输出 `5`、`unreachable`、`0`。自己写调用程序时，可以把 `main()` 保存到任意 `.cpp` 文件，再用 `-I include` 和 `src/*.cpp` 一起编译。

`Graph` 在内部保存原边表和邻接表。一条无向边在原边表里占一项，在邻接表里有两项，两项共享一个边号。例如两次添加 `1 2` 会产生两条平行边。找桥时需要跳过 DFS 的父边编号，这样才能考虑另一条平行边。`edge(id)` 可按原边号查端点和权值，边号从 `0` 开始。

大部分算法是 `const` 成员函数，调用时只读取图。访问标记、距离数组、匹配状态和剩余网络会在本次查询内建立。带花树、一般边染色和平面图判定的内部状态由对应实现管理，调用者只需要提供图。

## 课程主题和接口

表里的 `n` 是顶点数，`m` 是原边数。距离和容量使用 `long long`。

| 课件主题 | 对应接口 | 参数和返回值 |
| --- | --- | --- |
| 1 图的基本概念 | `Graph`、`add_edge`、`vertex_count`、`edge_count`、`edge` | 支持有向图、无向图、重边和自环。各算法对图有各自的限制。 |
| 2 连通和遍历 | `bfs(s)`、`dfs(s)`、`count_components()`、`is_bipartite()` | BFS 返回按点号索引的最少边数，`-1` 表示不可达。DFS 返回从 `s` 出发的首次访问顺序。连通分量和二分图判定用于无向图。 |
| 3 圈和遍历 | `euler_trail_undirected()`、`euler_trail_directed()` | Hierholzer 算法返回依次经过的顶点。有孤立点时只要求所有有边的部分能走完。无解返回空数组，无边图返回 `{1}`。 |
| 4 连通度 | `find_cuts_and_bridges()`、`biconnected_components()` | 前者返回 `{割点列表, 桥边号列表}`。点双分量用二维数组表示，桥单独成组，孤立点也是一组。 |
| 5 匹配 | `maximum_matching_pairs(left,right)`、`hopcroft_karp(left,right)`、`general_matching()` | 前两种用于二分图，传入互不相交的左右点集。第三种用带花树求一般无向无自环图的最大匹配。都返回原编号配对，数组大小就是匹配数。 |
| 6 单源最短路 | `dijkstra(s)`、`bellman_ford(s)` | Dijkstra 用于非负边权。Bellman–Ford 可以处理负边，从 `s` 可达负环时返回 `std::nullopt`。 |
| 7 多源最短路 | `floyd()`、`johnson()`、`floyd_bottleneck()` | Floyd 适用于无负环图。Johnson 用于有向图，有负环时返回 `std::nullopt`。瓶颈路径用于非负边权，路径代价取最大单边权。 |
| 8 最小生成树 | `prim(maximum)`、`kruskal(maximum)`、`DSU` | 两种生成树接口默认求最小总权，传 `true` 求最大总权。图不连通时返回 `std::nullopt`，适用无向图。 |
| 9 有向图 | `strongly_connected_components()`、`build_scc_dag(groups,map)`、`topological_sort()` | SCC 返回各组的原点号。缩点返回按 `0` 基分量号索引的邻接表，并写入原点到分量的映射。实例的拓扑排序返回原顶点号，有环时结果不足 `n`。 |
| 10 流网络 | `maximum_flow(s,t)` | Dinic。用有向边权表示非负容量，返回最大流量，允许平行边。 |
| 11 覆盖 | `minimum_edge_cover()`、`minimum_bipartite_vertex_cover()` | 边覆盖返回所选边，有孤立点时返回 `std::nullopt`。二分图点覆盖返回所选顶点，图无法二分时返回 `std::nullopt`。 |
| 12 染色 | `greedy_vertex_coloring()`、`edge_coloring()` | 点染色按点号贪心，有自环时返回 `std::nullopt`。边染色用于无向简单图，二分图用至多最大度数种色，一般图用至多最大度数加一种色。 |
| 13 平面 | `is_planar()` | 对无向简单图做左右平面性判定，返回布尔值。 |

附加接口 `count_distance_changing_updates(s,max_weight)` 对应 OJ 的最短路改权计数。它统计一次改动一条边权后，至少有一个顶点距离改变的方案数。输入是连通无向正权图，原权值和新权值均在 `1..max_weight`。

课件中仍待补充的题目包括 Fleury 欧拉迹算法、赋权邮递员问题、哈密尔顿路和支配集。第 14 讲开始进入代数主题，本表列的是前 13 讲中的图算法实现。

### 参数和结果的常见约定

- `dist[u]` 和 `matrix[u][v]` 使用原顶点编号，下标 `0` 留空。带权距离的不可达值是 `graph_oj::INF`。
- `Graph::topological_sort(dag)` 是已有的静态接口。它接受从 `0` 开始编号的邻接表，常用于缩点的结果。直接查询一张 `Graph` 时使用 `g.topological_sort()`。
- `vector` 返回路径、配对或分量时，数量通常直接取 `.size()`。欧拉迹序列的边数是顶点项数减一。
- 无向图遍历与点双查询可以带平行边。边染色和平面图判定会检查简单图条件。一般图匹配和最小边覆盖要求无自环。
- 最短路和最大流测试使用的权值、路径值和总流量都能放入 `long long`。调用带权短路时，有限值还需要小于 `INF`，并保证加减过程不会溢出。
- 二分图匹配接口的左右集合应各自无重复，点号合法。调用者可以传图中两个不相交的顶点子集，算法只处理两侧之间的边。匹配和覆盖方案的排列顺序允许有多种。

### 复杂度

| 实现 | 时间 | 说明 |
| --- | --- | --- |
| BFS、DFS、连通分量、二分判定、拓扑排序 | `O(n+m)` | 遍历邻接表。 |
| 割点与桥、点双、强连通分量、Hierholzer | `O(n+m)` | 图的 DFS 使用显式栈。 |
| Dijkstra、堆 Prim | `O((n+m) log(m+1))` | 堆允许重复条目。 |
| Bellman–Ford | `O(n(n+m))` | 每轮遍历顶点及其出边，无法继续松弛时提前结束。 |
| Floyd、瓶颈 Floyd | `O(n³)` | 距离矩阵占 `O(n²)` 空间。 |
| Johnson | `O(nm+n(n+m) log(m+1))` | 求势后逐个起点跑 Dijkstra，保存所有距离。 |
| Kruskal | `O(n+m log(m+1))` | 排序加并查集。 |
| DFS 增广匹配 | `O(n(n+m))` | 从左侧逐点寻找增广路。 |
| Hopcroft–Karp、二分图最小点覆盖 | `O((n+m)√n)` | 先求最大匹配，再用交替路径构造点覆盖。 |
| 带花树、最小边覆盖 | `O(n³)` | 边覆盖再给失配点各补一条边。 |
| Dinic 最大流 | `O(n²m)` | 一般容量网络的上界。 |
| 贪心点染色 | `O(n+m)` | 颜色从 `1` 开始编号，逐点选择最小可用色。 |
| 平面图判定 | `O(n+m log(m+1))` | 包含简单图检查和按嵌套深度排序。 |

## 命令行输入输出

命令行程序接收一个命令名。输入第一行是 `n m directed`，其中 `0` 表示无向，`1` 表示有向。接着是 `m` 行 `u v w`。不关心权值的算法可以把 `w` 填成 `1`。需要查询参数的命令继续从标准输入读取。

| 命令 | 图与附加输入 | 输出 |
| --- | --- | --- |
| `bfs`、`dfs` | 任意图，再读起点 `s` | BFS 输出 `1..n` 各点距离。DFS 输出访问顺序。 |
| `components`、`bipartite` | 无向 | 分量数或 `YES` / `NO`。 |
| `dijkstra`、`bellman-ford` | 带权图，再读起点 `s` | 一行距离，带权不可达显示 `INF`。Bellman–Ford 可能输出 `NEGATIVE CYCLE`。 |
| `floyd`、`bottleneck` | 带权图 | `n` 行矩阵，先按起点排列。 |
| `mst`、`maxst` | 无向、带权 | 最小或最大生成树总权，或 `DISCONNECTED`。 |
| `cuts` | 无向 | 第一行是割点，第二行是从 `0` 开始的桥边号。 |
| `blocks`、`scc` | 点双用无向图，强连通分量用有向图 | 首行组数，随后每组一行顶点。 |
| `topo` | 有向 | 拓扑序，或 `CYCLE`。 |
| `euler` | 任意图 | 一条欧拉迹，或 `NONE`。 |
| `matching`、`edge-cover` | 无向、无自环 | 首行边数，随后每行两个点。边覆盖无解时输出 `NONE`。 |
| `vertex-cover`、`vertex-color` | 无向 | 覆盖顶点列表或按点号排列的颜色。前提不满足时输出 `NONE`。 |
| `edge-color`、`planar` | 无向简单图 | 按边输入顺序输出边色，或 `YES` / `NO`。 |
| `flow` | 有向、非负容量，再读源 `s` 和汇 `t` | 最大流量。 |

例如 `examples/weighted.in` 中，顶点 `5` 是孤立点。运行 `dijkstra` 时，`1 → 2 → 3 → 4` 的总权为 `6`，所以输出 `0 3 5 6 INF`。复测时可以直接替换输入文件，程序只有一组图的输入。

PowerShell 中可以用管道读样例。

```powershell
Get-Content ./examples/weighted.in | ./.build/graph_cli.exe dijkstra
Get-Content ./examples/flow.in | ./.build/graph_cli.exe flow
```

## 文件放在哪里

```text
include/graph/graph.hpp      Graph、Edge、并查集及图算法接口
src/graph_queries.cpp        拓扑接口、点染色和二分图最小点覆盖
src/general_matching.cpp    带花树和最小边覆盖
src/coloring_planarity.cpp  边染色和平面图判定
examples/graph_cli.cpp       标准输入输出入口
examples/*.in、*.out         两组可直接运行的样例和预期结果
tests/test_graph.cpp         类接口测试
scripts/test.sh、test.ps1    编译并运行测试
```

测试包含重边上的桥、不可达点、负环、不连通的生成树、带自环的欧拉迹、缩点后的拓扑序、最大流重复调用，以及 `K5` 和 `K3,3`。多解问题按性质检查。例如欧拉迹逐条核对原边出现次数，匹配核对端点没有重复并用小图穷举检查最优值，边染色核对共端点边的颜色不同。
