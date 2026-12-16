#pragma once

#include <algorithm>
#include <climits>
#include <functional>
#include <numeric>
#include <optional>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace graph_oj {

using std::fill;
using std::greater;
using std::invalid_argument;
using std::iota;
using std::max;
using std::min;
using std::nullopt;
using std::optional;
using std::out_of_range;
using std::pair;
using std::priority_queue;
using std::queue;
using std::reverse;
using std::sort;
using std::swap;
using std::unique;
using std::vector;

// 带权距离矩阵和距离数组统一用该值表示不可达.
inline constexpr long long INF = 1LL << 62;


class DSU {
    vector<int> parent, size;

public:


    // 函数 01 - DSU
    // 作用: 让每个顶点起初独自成组.
    // 输入: n 为顶点数.
    // 输出: 构造含 n 组的并查集.
    explicit DSU(int n) : parent(n+1), size(n+1,1) {
        iota(parent.begin(),parent.end(),0);
    }


    // 函数 02 - find
    // 作用: 查一个顶点所在组的代表并压缩路径.
    // 输入: u 为顶点编号.
    // 输出: u 所在组的代表编号.
    // 找代表并压缩路径.
    // 返回 u 的根代表; 递归返回时让路径上的点直接指向根.
    int find(int u){
        if(parent[u] != u) parent[u] = find(parent[u]);
        return parent[u];
    }


    // 函数 03 - unite
    // 作用: 按组大小合并两个不同的组.
    // 输入: u, v 为要合并的两个顶点.
    // 输出: 成功合并返回 true; 已经同组返回 false.
    // 较小组挂到较大组. 同组则返回 false.
    // 先找到两组的根, 只有根不同时才合并; 返回值可直接用于选生成树的边.
    bool unite(int u,int v){
        u = find(u);
        v = find(v);
        if(u == v) return false;
        if(size[u] < size[v]) swap(u,v);
        parent[v] = u;
        size[u] += size[v];
        return true;
    }
};

// u 和 v 是原边端点, 按 add_edge 的参数顺序保存.
// w 为边权.
struct Edge {
    int u, v;
    long long w;
};

// to 是邻点, id 是原始边编号.
struct AdjEdge {
    int to, id;
    long long w;
};
// 顶点从 1 开始, 边编号从 0 开始.
// 原边表保持输入顺序, edges[id] 与邻接记录中的 id 对应.
// 每个 adj[u] 是顶点 u 的邻边列表, 孤点对应空列表.
class Graph {
private:
    int n, m = 0;
    bool directed;
    vector<Edge> edges;
    vector<vector<AdjEdge>> adj;

    static int check_size(int n){
        if(n < 1) throw invalid_argument("vertex count must be positive");
        return n;
    }


    void check_vertex(int u) const {
        if(u < 1 || u > n) throw out_of_range("vertex outside 1..n");
    }


    void check_simple_undirected() const;
public:


    // 函数 04 - Graph
    // 作用: 初始化图, 并分配每个顶点的邻接表.
    // 输入: n 为顶点数; directed 决定是有向图还是无向图.
    // 输出: 构造一张空边图.
    // 构造函数分配 1..n 的邻接表; 默认按无向图建边, 需要有向图时传 true.
    explicit Graph(int n, bool directed = false)
        : n(check_size(n)), directed(directed), adj(this->n+1) {}


    // 函数 05 - add_edge
    // 作用: 保存一条边及它的邻接记录.
    // 输入: u, v 为端点; w 为边权, 省略时取 1.
    // 输出: 无返回值; 更新边表, 边数和邻接表.
    // 原边存一次. 无向边的两项邻接记录共用 id.
    void add_edge(int u, int v, long long w = 1){
        check_vertex(u);
        check_vertex(v);
        int id = m++;
        edges.push_back({u,v,w});
        adj[u].push_back({v,id,w});
        if(!directed) adj[v].push_back({u,id,w});
    }


    // 函数 06 - bfs
    // 作用: 广度优先搜索, 计算无权最短距离.
    // 输入: s 为起点, 邻接表只存允许行走的方向.
    // 输出: 距离数组, dist[v]=-1 表示不可达.
    // 求无权最短距离. dist[u] 按边数计, -1 表示不可达.
    // 实现要点
    // dist 是从起点走过的最少边数; -1 也用来判定是否已发现该点.
    // 入队时标记, 避免重复入队
    vector<int> bfs(int s) const {
        check_vertex(s);
        vector<int> dist(n+1,-1);
        queue<int> q;
        dist[s] = 0;
        q.push(s);
        while(!q.empty()){
            int u = q.front();
            q.pop();
            for(const AdjEdge& e : adj[u]){
                if(dist[e.to] == -1){
                    dist[e.to] = dist[u]+1;
                    q.push(e.to);
                }
            }
        }
        return dist;
    }


    // 函数 07 - dfs
    // 作用: 深度优先搜索, 记录顶点首次访问顺序.
    // 输入: s 为起点.
    // 输出: 从 s 出发能访问到的顶点, 按发现先后排列.
    // 显式栈深搜, 返回顶点的首次访问顺序, 长链无需递归.
    // 实现要点
    // next 记住每个点扫到了哪里; order 记录发现顺序; stack 保存尚未退回的 DFS 层次.
    // u 的子分支已经全部完成
    vector<int> dfs(int s) const {
        check_vertex(s);
        vector<int> next(n+1,0), order{s}, stack{s};
        vector<char> visited(n+1,false);
        visited[s] = true;
        while(!stack.empty()){
            int u = stack.back();
            if(next[u] == (int)adj[u].size()){
                stack.pop_back();
                continue;
            }
            int v = adj[u][next[u]++].to;
            if(!visited[v]){
                visited[v] = true;
                order.push_back(v);
                stack.push_back(v);
            }
        }
        return order;
    }


    // 函数 08 - count_components
    // 作用: 统计无向图的连通分量数.
    // 输入: banned 为跳过的顶点, 0 表示统计整张图.
    // 输出: 未删点部分的连通分量数, 孤点也计入.
    // 无向图. 所有 BFS 共用 seen; 孤点单独算一个分量.
    // banned=0 保留所有点. 否则在遍历时跳过被删的顶点.
    // 实现要点
    // 整张图共用 seen, 上一组访问留下的标记要保留.
    int count_components(int banned = 0) const {
        vector<char> seen(n+1,false);
        int count = 0;
        for(int root=1;root<=n;root++){
            if(root == banned || seen[root]) continue;
            count++;
            queue<int> q;
            q.push(root);
            seen[root] = true;
            while(!q.empty()){
                int u = q.front();
                q.pop();
                for(const AdjEdge& e : adj[u]){
                    int v = e.to;
                    if(v != banned && !seen[v]){
                        seen[v] = true;
                        q.push(v);
                    }
                }
            }
        }
        return count;
    }


    // 函数 09 - is_bipartite
    // 作用: 用 BFS 检查相邻顶点是否能异色.
    // 输入: 当前无向图, 允许多个连通分量.
    // 输出: 能完成二染色返回 true, 出现同色冲突返回 false.
    // 无向图. -1 未染色, 0/1 为两侧, 含自环时会出现同色冲突.
    // 实现要点
    // color[u] 为 -1 时尚未染色, 0 和 1 对应二分图的两侧.
    bool is_bipartite() const {
        vector<int> color(n+1,-1);
        for(int root=1;root<=n;root++){
            if(color[root] != -1) continue;
            queue<int> q;
            q.push(root);
            color[root] = 0;
            while(!q.empty()){
                int u = q.front();
                q.pop();
                for(const AdjEdge& e : adj[u]){
                    int v = e.to;
                    if(color[v] == -1){
                        color[v] = 1-color[u];
                        q.push(v);
                    }
                    else if(color[v] == color[u]) return false;
                }
            }
        }
        return true;
    }


    // 函数 10 - floyd
    // 作用: 计算普通全源最短路.
    // 输入: 当前带权图, 使用有限最短距离的前提是无负环.
    // 输出: dist[s][t] 为最短距离; INF 表示不可达.
    // 全源最短路, 允许负权边. 使用结果时要求无负环.
    // dist[u][v] 为 1LL<<62 表示不可达. O(n^3) 时间, O(n^2) 空间.
    // 实现要点
    // 先把所有点对设为不可达, 再用零对角线和直接边初始化.
    // 处理完 k, 允许使用编号 1..k 作为中转点.
    vector<vector<long long>> floyd() const {
        vector<vector<long long>> dist(n+1,vector<long long>(n+1,INF));
        for(int u=1;u<=n;u++){
            dist[u][u] = 0;
            for(const AdjEdge& e : adj[u])
                dist[u][e.to] = min(dist[u][e.to],e.w);
        }
        for(int k=1;k<=n;k++)
            for(int i=1;i<=n;i++) if(dist[i][k] != INF)
                for(int j=1;j<=n;j++) if(dist[k][j] != INF){
                    long long candidate = dist[i][k] + dist[k][j];
                    dist[i][j] = min(dist[i][j],candidate);
                }
        return dist;
    }


    // 函数 11 - floyd_bottleneck
    // 作用: 计算任意两点间的最小瓶颈值.
    // 输入: 当前正权图.
    // 输出: dist[s][t] 为最小可能的最大边权; INF 表示不可达.
    // 正权图的最小瓶颈值, 拼接时取两段瓶颈的最大值.
    // dist[u][v] 为 1LL<<62 表示不可达. O(n^3) 时间, O(n^2) 空间.
    // 实现要点
    // 处理完 k, 允许使用编号 1..k 作为中转点.
    vector<vector<long long>> floyd_bottleneck() const {
        vector<vector<long long>> dist(n+1,vector<long long>(n+1,INF));
        for(int u=1;u<=n;u++){
            dist[u][u] = 0;
            for(const AdjEdge& e : adj[u])
                dist[u][e.to] = min(dist[u][e.to],e.w);
        }
        for(int k=1;k<=n;k++)
            for(int i=1;i<=n;i++) if(dist[i][k] != INF)
                for(int j=1;j<=n;j++) if(dist[k][j] != INF){
                    long long candidate = max(dist[i][k],dist[k][j]);
                    dist[i][j] = min(dist[i][j],candidate);
                }
        return dist;
    }


    // 函数 12 - dijkstra
    // 作用: 求单源最短路.
    // 输入: s 为起点, 图中所有边权必须非负.
    // 输出: dist[v] 为最短距离; INF 表示不可达.
    // 非负边权单源最短路. dist[v] 为 INF 表示不可达.
    // 实现要点
    // 堆项按"优先值, 顶点编号"的顺序保存; shortest path 中优先值是候选距离, Prim 中是接入边权.
    // 跳过被更新过的旧距离
    vector<long long> dijkstra(int s) const {
        check_vertex(s);
        vector<long long> dist(n+1,INF);
        using State = pair<long long,int>;
        priority_queue<State,vector<State>,greater<State>> pq;
        dist[s] = 0;
        pq.push({0,s});
        while(!pq.empty()){
            auto [d,u] = pq.top();
            pq.pop();
            if(d != dist[u]) continue;
            for(const AdjEdge& e : adj[u]){
                long long candidate = d + e.w;
                if(candidate < dist[e.to]){
                    dist[e.to] = candidate;
                    pq.push({candidate,e.to});
                }
            }
        }
        return dist;
    }


    // 函数 13 - bellman_ford
    // 作用: 通过多轮松弛求允许负边的单源最短路.
    // 输入: s 为起点.
    // 输出: 距离数组; 若从 s 能到达负环, 则返回 nullopt.
    // 用邻接表扫描有向边. 可达负环返回 nullopt, INF 表示不可达.
    // 实现要点
    // 第 n 轮仍能更新
    optional<vector<long long>> bellman_ford(int s) const {
        check_vertex(s);
        vector<long long> dist(n+1,INF);
        dist[s] = 0;
        for(int round=1;round<=n;round++){
            bool changed = false;
            for(int u=1;u<=n;u++) if(dist[u] != INF){
                for(const AdjEdge& e : adj[u]){
                    long long candidate = dist[u]+e.w;
                    if(candidate < dist[e.to]){
                        dist[e.to] = candidate;
                        changed = true;
                    }
                }
            }
            if(!changed) return dist;
        }
        return nullopt;
    }


    // 函数 14 - johnson
    // 作用: 重赋权后逐起点跑 Dijkstra, 计算全源最短路.
    // 输入: 当前有向带权图.
    // 输出: 原图距离矩阵, INF 表示不可达; 若有负环, 则返回 nullopt.
    // 有向图. h[u] 是超级源点到 u 的距离, 调整后用 Dijkstra.
    // 有负环返回 nullopt, 矩阵里 INF 表示不可达.
    // 实现要点
    // 把超级源点到各点的零权边视作已经松弛, 随后扫描原边求 h.
    // 超级源的零权边已经松弛
    optional<vector<vector<long long>>> johnson() const {
        vector<long long> h(n+1,0);
        for(int round=1;round<=n;round++){
            bool changed = false;
            for(const Edge& e : edges){
                long long candidate = h[e.u]+e.w;
                if(candidate < h[e.v]){
                    h[e.v] = candidate;
                    changed = true;
                }
            }
            if(!changed) break;
            if(round == n) return nullopt;
        }

        Graph reweighted(n,true);
        for(const Edge& e : edges)
            reweighted.add_edge(e.u,e.v,e.w+h[e.u]-h[e.v]);

        vector<vector<long long>> result(n+1);
        for(int s=1;s<=n;s++){
            result[s] = reweighted.dijkstra(s);
            for(int t=1;t<=n;t++) if(result[s][t] != INF)
                result[s][t] += h[t]-h[s];
        }
        return result;
    }


    // 函数 15 - prim
    // 作用: 用最佳单边接入值构造生成树.
    // 输入: 当前无向带权图; maximum=true 求最大生成树.
    // 输出: 生成树总边权; 不连通返回 nullopt.
    // 无向图. best[v] 是将 v 接入当前树的最佳单条边权.
    // maximum=true 求最大生成树. 不连通返回 nullopt.
    // 实现要点
    // best[v] 是目前最好的树边权; known[v] 表示这个值是否已经有候选边.
    // 局部函数 - compare
    // 作用: 决定 Prim 的候选堆先弹谁.
    // 输入: a, b 为两个 {接入边权, 顶点编号} 项.
    // 输出: a 优先级低于 b 时返回 true.
    optional<long long> prim(bool maximum = false) const {
        vector<long long> best(n+1,0);
        vector<char> used(n+1,false), known(n+1,false);
        using State = pair<long long,int>;


        auto compare = [maximum](const State& a,const State& b){
            return maximum ? a.first < b.first : a.first > b.first;
        };
        priority_queue<State,vector<State>,decltype(compare)> pq(compare);
        pq.push({0,1});
        known[1] = true;
        long long ans = 0;
        int count = 0;
        while(!pq.empty()){
            auto [w,u] = pq.top();
            pq.pop();
            if(used[u] || w != best[u]) continue;
            used[u] = true;
            ans += w;
            count++;
            for(const AdjEdge& e : adj[u]){
                int v = e.to;
                if(!used[v] && (!known[v] || (maximum ? e.w > best[v] : e.w < best[v]))){
                    best[v] = e.w;
                    known[v] = true;
                    pq.push({e.w,v});
                }
            }
        }
        if(count != n) return nullopt;
        return ans;
    }


    // 函数 16 - kruskal
    // 作用: 按边权扫描, 用并查集避开环.
    // 输入: 当前无向带权图; maximum=true 时按边权降序.
    // 输出: 生成树总边权; 不连通返回 nullopt.
    // 无向图. 按边权排序后, 用 DSU 跳过会成环的边.
    // maximum=true 求最大生成树. 不连通返回 nullopt.
    // 实现要点
    // 原边表下标继续作为边编号
    optional<long long> kruskal(bool maximum = false) const {
        vector<Edge> sorted = edges;
        sort(sorted.begin(),sorted.end(),[maximum](const Edge& a,const Edge& b){
            return maximum ? a.w > b.w : a.w < b.w;
        });
        DSU dsu(n);
        long long ans = 0;
        int count = 0;
        for(const Edge& e : sorted){
            if(dsu.unite(e.u,e.v)){
                ans += e.w;
                count++;
                if(count == n-1) break;
            }
        }
        if(count != n-1) return nullopt;
        return ans;
    }


    // 函数 17 - find_cuts_and_bridges
    // 作用: 通过一遍迭代 Tarjan 同时找割点和桥.
    // 输入: 当前无向图, 可含重边.
    // 输出: {割点顶点编号列表, 桥的原边编号列表}.
    // 无向图迭代 Tarjan. first 是割点, second 是桥的原始边编号.
    // parent_edge 只跳过父边, 允许两点之间有多条边.
    // 实现要点
    // dfn/low 分别是首次访问时间与低值; ptr 记邻接位置; parent_edge 是入边编号; children 数树孩子.
    pair<vector<int>,vector<int>> find_cuts_and_bridges() const {
        vector<int> dfn(n+1), low(n+1), ptr(n+1), parent_edge(n+1,-1), children(n+1);
        vector<char> is_cut(n+1,false);
        vector<int> bridges, stack;
        int timer = 0;
        for(int root=1;root<=n;root++){
            if(dfn[root]) continue;
            stack.push_back(root);
            dfn[root] = low[root] = ++timer;
            while(!stack.empty()){
                int u = stack.back();
                if(ptr[u] < (int)adj[u].size()){
                    const AdjEdge& e = adj[u][ptr[u]++];
                    if(e.id == parent_edge[u]) continue;
                    int v = e.to;
                    if(dfn[v]){
                        low[u] = min(low[u],dfn[v]);
                    }else{
                        dfn[v] = low[v] = ++timer;
                        parent_edge[v] = e.id;
                        children[u]++;
                        stack.push_back(v);
                    }
                }else{
                    stack.pop_back();
                    if(!stack.empty()){
                        int p = stack.back();
                        low[p] = min(low[p],low[u]);
                        if(p != root && low[u] >= dfn[p]) is_cut[p] = true;
                        if(low[u] > dfn[p]) bridges.push_back(parent_edge[u]);
                    }
                }
            }
            is_cut[root] = children[root] >= 2;
        }
        vector<int> cuts;
        for(int u=1;u<=n;u++) if(is_cut[u]) cuts.push_back(u);
        return {cuts,bridges};
    }


    // 函数 18 - biconnected_components
    // 作用: 用边栈收集点双连通分量.
    // 输入: 当前无向图, 桥和孤点按题意各自成块.
    // 输出: 点双分量列表, 每组包含原顶点编号, 割点可以出现在多组.
    // 无向图. 返回每个点双分量的顶点列表. 桥, 孤点单独成块.
    // 实现要点
    // dfs_stack 模拟递归; edge_stack 收待归组的边; seen_block 给当前块的顶点去重.
    // 进入分支的树边
    // 从后代看到的返祖边
    vector<vector<int>> biconnected_components() const {
        vector<int> dfn(n+1), low(n+1), ptr(n+1), parent_edge(n+1,-1);
        vector<int> seen_block(n+1), dfs_stack, edge_stack;
        vector<vector<int>> result;
        int timer = 0;
        for(int root=1;root<=n;root++){
            if(dfn[root]) continue;
            dfn[root] = low[root] = ++timer;
            dfs_stack.push_back(root);
            bool has_child = false;
            while(!dfs_stack.empty()){
                int u = dfs_stack.back();
                if(ptr[u] < (int)adj[u].size()){
                    const AdjEdge& e = adj[u][ptr[u]++];
                    int v = e.to;
                    if(v == u || e.id == parent_edge[u]) continue;
                    if(!dfn[v]){
                        if(u == root) has_child = true;
                        parent_edge[v] = e.id;
                        edge_stack.push_back(e.id);
                        dfs_stack.push_back(v);
                        dfn[v] = low[v] = ++timer;
                    }else if(dfn[v] < dfn[u]){
                        edge_stack.push_back(e.id);
                        low[u] = min(low[u],dfn[v]);
                    }
                }else{
                    dfs_stack.pop_back();
                    if(dfs_stack.empty()) break;
                    int p = dfs_stack.back();
                    low[p] = min(low[p],low[u]);
                    if(low[u] >= dfn[p]){
                        result.emplace_back();
                        int block = (int)result.size();
                        while(true){
                            int id = edge_stack.back();
                            edge_stack.pop_back();
                            for(int v : {edges[id].u, edges[id].v})
                                if(seen_block[v] != block){
                                    seen_block[v] = block;
                                    result.back().push_back(v);
                                }
                            if(id == parent_edge[u]) break;
                        }
                    }
                }
            }
            if(!has_child) result.push_back({root});
        }
        return result;
    }


    // 函数 19 - strongly_connected_components
    // 作用: 用 Tarjan 找互相可达的顶点组.
    // 输入: 当前有向图.
    // 输出: 各强连通分量, 每个原顶点恰属一组.
    // 有向图迭代 Tarjan. dfs_stack 跟踪调用, vertex_stack 等待分组.
    // 实现要点
    // dfn 为 0 表示未发现; low 用于识别 SCC 根; 两个栈分别跟踪 DFS 进度和等待分组的顶点.
    // 局部函数 - enter
    // 作用: 模拟首次进入一个 Tarjan DFS 顶点.
    // 输入: u 为新发现的点.
    // 输出: 无返回值; 写时间戳并压入两个栈.
    // 首次发现 u 时, 分配时间戳并压入两个栈. 回退 DFS 时, u 仍可能留在待分组栈.
    vector<vector<int>> strongly_connected_components() const {
        vector<int> dfn(n+1), low(n+1), ptr(n+1), dfs_stack, vertex_stack;
        vector<char> in_stack(n+1,false);
        vector<vector<int>> result;
        int timer = 0;


        auto enter = [&](int u){
            dfn[u] = low[u] = ++timer;
            dfs_stack.push_back(u);
            vertex_stack.push_back(u);
            in_stack[u] = true;
        };
        for(int root=1;root<=n;root++){
            if(dfn[root]) continue;
            enter(root);
            while(!dfs_stack.empty()){
                int u = dfs_stack.back();
                if(ptr[u] < (int)adj[u].size()){
                    int v = adj[u][ptr[u]++].to;
                    if(!dfn[v]) enter(v);
                    else if(in_stack[v]) low[u] = min(low[u],dfn[v]);
                }else{
                    if(low[u] == dfn[u]){
                        result.emplace_back();
                        while(true){
                            int v = vertex_stack.back();
                            vertex_stack.pop_back();
                            in_stack[v] = false;
                            result.back().push_back(v);
                            if(v == u) break;
                        }
                    }
                    dfs_stack.pop_back();
                    if(!dfs_stack.empty()){
                        int p = dfs_stack.back();
                        low[p] = min(low[p],low[u]);
                    }
                }
            }
        }
        return result;
    }


    // 函数 20 - build_scc_dag
    // 作用: 把每个强连通分量压成一个新点.
    // 输入: components 为 SCC 划分; component_of 是待填入的映射数组.
    // 输出: 返回 0 基的 DAG 邻接表, 并通过引用写出每个原顶点的分量编号.
    // 将每个 SCC 压成一个点. component_of[u] 为原点 u 的分量编号.
    // 返回编号从 0 开始的 DAG 邻接表, 重复的跨分量边去重.
    vector<vector<int>> build_scc_dag(const vector<vector<int>>& components,
                                     vector<int>& component_of) const {
        int count = (int)components.size();
        component_of.assign(n+1,-1);
        vector<vector<int>> dag(count);
        for(int i=0;i<count;i++)
            for(int u : components[i]) component_of[u] = i;
        for(const Edge& e : edges){
            int from = component_of[e.u], to = component_of[e.v];
            if(from != to) dag[from].push_back(to);
        }
        for(auto& row : dag){
            sort(row.begin(),row.end());
            row.erase(unique(row.begin(),row.end()),row.end());
        }
        return dag;
    }


    // 函数 21 - topological_sort
    // 作用: 用入度队列生成拓扑顺序.
    // 输入: dag 为从 0 开始编号的有向邻接表.
    // 输出: 排出的顶点顺序, 长度小于 dag.size() 表示图有环.
    // 输入 0 编号有向图. 入度为 0 的点先排.
    // 返回顺序少于顶点数, 说明图中有环.
    // 实现要点
    // indegree 随已处理的出边减少; order 按出队顺序保存拓扑序.
    static vector<int> topological_sort(const vector<vector<int>>& dag){
        int size = (int)dag.size();
        vector<int> indegree(size), order;
        queue<int> q;
        for(const auto& row : dag) for(int v : row) indegree[v]++;
        for(int u=0;u<size;u++) if(indegree[u] == 0) q.push(u);
        while(!q.empty()){
            int u = q.front();
            q.pop();
            order.push_back(u);
            for(int v : dag[u]) if(--indegree[v] == 0) q.push(v);
        }
        return order;
    }


    // 函数 22 - euler_trail_undirected
    // 作用: 用 Hierholzer 构造无向欧拉迹.
    // 输入: 当前无向图, 顶点至少一个, 每条无向边的两项记录共享 id.
    // 输出: 行走的顶点序列; 无解返回空数组, 无边返回 {1}.
    // 无向图. 每条边共享一个 id, 无解返回空路径.
    // 实现要点
    // ptr 是邻接表进度; stack 记录当前行走位置; trail 收集退栈顶点, 最后反转.
    // 边编号用于判断整条无向边是否走过, 两个邻接记录共用这一标记.
    vector<int> euler_trail_undirected() const {
        if(m == 0) return {1};
        int start = -1;
        vector<int> odd;
        for(int u=1;u<=n;u++){
            if(!adj[u].empty() && start == -1) start = u;
            if(adj[u].size()%2) odd.push_back(u);
        }
        if(!odd.empty() && odd.size() != 2) return {};
        if(!odd.empty()) start = odd[0];
        vector<int> ptr(n+1), stack{start}, trail;
        vector<char> used(m,false);
        while(!stack.empty()){
            int u = stack.back();
            if(ptr[u] == (int)adj[u].size()){
                trail.push_back(u);
                stack.pop_back();
            }else{
                const AdjEdge& e = adj[u][ptr[u]++];
                if(!used[e.id]){
                    used[e.id] = true;
                    stack.push_back(e.to);
                }
            }
        }
        if((int)trail.size() != m+1) return {};
        reverse(trail.begin(),trail.end());
        return trail;
    }


    // 函数 23 - euler_trail_directed
    // 作用: 按入度和出度选起点并构造有向欧拉迹.
    // 输入: 当前有向图, 每条边只存一项出边, 顶点至少一个.
    // 输出: 行走的顶点序列; 无解返回空数组, 无边返回 {1}.
    // 有向图. 若存在开放欧拉迹, 从出度比入度多 1 的点出发.
    vector<int> euler_trail_directed() const {
        if(m == 0) return {1};
        vector<int> indegree(n+1);
        for(const Edge& e : edges) indegree[e.v]++;
        int start = -1, finish = -1, any_start = -1;
        for(int u=1;u<=n;u++){
            if(!adj[u].empty()) any_start = u;
            int diff = (int)adj[u].size()-indegree[u];
            if(diff == 1 && start == -1) start = u;
            else if(diff == -1 && finish == -1) finish = u;
            else if(diff != 0) return {};
        }
        if((start == -1) != (finish == -1)) return {};
        if(start == -1) start = any_start;
        vector<int> ptr(n+1), stack{start}, trail;
        while(!stack.empty()){
            int u = stack.back();
            if(ptr[u] == (int)adj[u].size()){
                trail.push_back(u);
                stack.pop_back();
            }else{
                stack.push_back(adj[u][ptr[u]++].to);
            }
        }
        if((int)trail.size() != m+1) return {};
        reverse(trail.begin(),trail.end());
        return trail;
    }


    // 函数 24 - maximum_matching_pairs
    // 作用: 用普通 DFS 增广求具体匹配, 写法简洁, 适合小图.
    // 输入: left, right 为两个互不相交的原顶点集合.
    // 输出: {左点,右点} 列表, size() 就是最大匹配数.
    // 适合小图: 只维护右点搭档和本次 DFS 的右点访问标记.
    // 每个结果 pair 为 {左点,右点}, pairs.size() 即匹配数.
    // 实现要点
    // 局部函数 - augment
    // 作用: 尝试给左点寻找空位, 必要时递归挪动旧搭档.
    // 输入: u 为当前左点; self 用于递归; 访问和匹配数组由外层提供.
    // 输出: 找到增广路返回 true, 否则返回 false.
    // 尝试给左点 u 找到空闲右点. 若右点被占, 就递归尝试给原搭档换位置.
    vector<pair<int,int>> maximum_matching_pairs(const vector<int>& left,
                                                 const vector<int>& right) const {
        vector<char> is_right(n+1,false), visited(n+1,false);
        vector<int> match_right(n+1);
        for(int v : right) is_right[v] = true;


        auto augment = [&](auto&& self,int u) -> bool {
            for(const AdjEdge& e : adj[u]){
                int v = e.to;
                if(!is_right[v] || visited[v]) continue;
                visited[v] = true;
                if(!match_right[v] || self(self,match_right[v])){
                    match_right[v] = u;
                    return true;
                }
            }
            return false;
        };
        for(int u : left){
            fill(visited.begin(),visited.end(),false);
            augment(augment,u);
        }
        vector<pair<int,int>> pairs;
        for(int v : right) if(match_right[v]) pairs.push_back({match_right[v],v});
        return pairs;
    }


    // 函数 25 - hopcroft_karp
    // 作用: 用 BFS 分层批量增广, 适合大图.
    // 输入: left, right 为两个互不相交的原顶点集合.
    // 输出: {左点,右点} 列表, size() 就是最大匹配数.
    // 适合大图: BFS 分层后批量找最短增广路.
    // 左右集合使用原图编号, 返回配对, pairs.size() 是匹配数.
    // 实现要点
    // 左右各存一份匹配, 0 表示空闲; level 由 BFS 写入; ptr 在每个增广轮次重置.
    // 以左到右的步数计
    // stack 记录增广路中的左点; chosen 记录每步选择的右点; 找到终点后逐对更新匹配.
    vector<pair<int,int>> hopcroft_karp(const vector<int>& left,
                                        const vector<int>& right) const {
        vector<char> is_right(n+1,false);
        for(int v : right) is_right[v] = true;
        vector<int> match_left(n+1), match_right(n+1), level(n+1), ptr(n+1);
        while(true){
            fill(level.begin(),level.end(),-1);
            queue<int> q;
            for(int u : left) if(!match_left[u]){
                level[u] = 0;
                q.push(u);
            }
            int shortest = INT_MAX;
            while(!q.empty()){
                int u = q.front();
                q.pop();
                int depth = level[u]+1;
                if(depth >= shortest) continue;
                for(const AdjEdge& e : adj[u]) if(is_right[e.to]){
                    int old = match_right[e.to];
                    if(!old) shortest = depth;
                    else if(level[old] == -1){
                        level[old] = depth;
                        q.push(old);
                    }
                }
            }
            if(shortest == INT_MAX) break;
            fill(ptr.begin(),ptr.end(),0);
            for(int start : left) if(!match_left[start] && level[start] == 0){
                vector<int> stack{start}, chosen;
                while(!stack.empty()){
                    int u = stack.back();
                    if(ptr[u] == (int)adj[u].size()){
                        level[u] = -1;
                        stack.pop_back();
                        if(!chosen.empty()) chosen.pop_back();
                        continue;
                    }
                    int v = adj[u][ptr[u]++].to;
                    if(!is_right[v]) continue;
                    int old = match_right[v];
                    int depth = level[u]+1;
                    if(!old && depth == shortest){
                        chosen.push_back(v);
                        for(int i=0;i<(int)stack.size();i++){
                            match_left[stack[i]] = chosen[i];
                            match_right[chosen[i]] = stack[i];
                        }
                        break;
                    }
                    if(old && depth < shortest && level[old] == depth){
                        chosen.push_back(v);
                        stack.push_back(old);
                    }
                }
            }
        }
        vector<pair<int,int>> pairs;
        for(int v : right) if(match_right[v]) pairs.push_back({match_right[v],v});
        return pairs;
    }


    // 函数 26 - maximum_flow
    // 作用: 用 Dinic 计算从源到汇最多能送多少.
    // 输入: s 为源点, t 为汇点; 原图的有向边权代表容量.
    // 输出: 最大流值, 查询使用局部剩余网络.
    // 有向网络, 每条原边的 w 是非负容量.
    // 剩余网络是本次查询的局部数据. 返回 s 到 t 的最大流.
    // 实现要点
    // to 是终点. rev 是配对反向边在终点邻接表中的下标.
    // cap 是边的剩余容量.
    // level 保存这一轮的层次; ptr 记住每个点扫描过哪些剩余边, 同一轮继续使用.
    // 局部函数 - bfs
    // 作用: 在剩余网络中给顶点分层.
    // 输入: 使用外层的源点, 汇点和剩余网络.
    // 输出: 汇点可达时返回 true, 并写入 level.
    // 返回汇点是否可达. 用 level 写出每个顶点在剩余网络里的最短边数层次.
    // 局部函数 - dfs
    // 作用: 沿当前 BFS 层次尝试向终点送流.
    // 输入: u 为当前点; limit 为这趟流量上限; self 用于递归.
    // 输出: 实际送到汇点的流量, 失败时返回 0.
    // 返回从 u 继续沿层次边实际送到汇点的量. limit 是沿途容量最小值给出的上限.
    long long maximum_flow(int s,int t) const {
        check_vertex(s);
        check_vertex(t);
        if(!directed) throw invalid_argument("maximum_flow needs a directed graph");
        for(const Edge& edge : edges)
            if(edge.w < 0) throw invalid_argument("capacity cannot be negative");
        if(s == t) return 0;
        struct FlowEdge {
            int to, rev;
            long long cap;
        };
        vector<vector<FlowEdge>> residual(n+1);
        for(const Edge& e : edges) if(e.u != e.v && e.w > 0){
            int a = (int)residual[e.u].size(), b = (int)residual[e.v].size();
            residual[e.u].push_back({e.v,b,e.w});
            residual[e.v].push_back({e.u,a,0});
        }
        vector<int> level(n+1), ptr(n+1);


        auto bfs = [&](){
            fill(level.begin(),level.end(),-1);
            queue<int> q;
            level[s] = 0;
            q.push(s);
            while(!q.empty()){
                int u = q.front();
                q.pop();
                for(const auto& e : residual[u]) if(e.cap > 0 && level[e.to] == -1){
                    level[e.to] = level[u]+1;
                    q.push(e.to);
                }
            }
            return level[t] != -1;
        };


        auto dfs = [&](auto&& self,int u,long long limit) -> long long {
            if(u == t) return limit;
            for(int& i=ptr[u];i<(int)residual[u].size();i++){
                auto& e = residual[u][i];
                if(e.cap == 0 || level[e.to] != level[u]+1) continue;
                long long pushed = self(self,e.to,min(limit,e.cap));
                if(pushed > 0){
                    e.cap -= pushed;
                    residual[e.to][e.rev].cap += pushed;
                    return pushed;
                }
            }
            return 0;
        };
        long long flow = 0;
        while(bfs()){
            fill(ptr.begin(),ptr.end(),0);
            while(long long pushed = dfs(dfs,s,LLONG_MAX)) flow += pushed;
        }
        return flow;
    }


    // 函数 27 - count_distance_changing_updates
    // 作用: 统计改变原最短距离向量的单边改权操作数.
    // 输入: s 为起点; max_weight 是原权值及可选新权值的上限.
    // 输出: 有效的 {原边,新权值} 方案总数.
    // 无向, 连通, 正权, 原边权和新权值均在 1..max_weight.
    // 只跑一次 Dijkstra, 返回改变距离向量的 (边,新权值) 数量.
    // 实现要点
    // shortest_in[v] 数符合 dist[u]+w==dist[v] 的入边, 用来判断最短路入口是否唯一.
    long long count_distance_changing_updates(int s,long long max_weight) const {
        check_vertex(s);
        auto dist = dijkstra(s);
        vector<int> shortest_in(n+1,0);
        for(const Edge& e : edges){
            if(dist[e.u]+e.w == dist[e.v]) shortest_in[e.v]++;
            else if(dist[e.v]+e.w == dist[e.u]) shortest_in[e.u]++;
        }
        long long ans = 0;
        for(const Edge& e : edges){
            int u = e.u, v = e.v;
            if(dist[u] > dist[v]) swap(u,v);
            long long gap = dist[v]-dist[u];
            ans += max(0LL,gap-1);
            if(gap == e.w && shortest_in[v] == 1) ans += max_weight-e.w;
        }
        return ans;
    }


    // 返回图的基本信息. edge(id) 按加入顺序查询, id 从 0 开始.
    int vertex_count() const { return n; }
    int edge_count() const { return m; }
    bool is_directed() const { return directed; }
    const Edge& edge(int id) const { return edges.at(id); }


    // 按当前图做拓扑排序. 返回原顶点编号, 长度小于 n 表示有环.
    vector<int> topological_sort() const;


    // 返回一组一般图最大匹配. 每个 pair 的两个端点均使用原编号.
    vector<pair<int,int>> general_matching() const;


    // 无孤点时返回最小边覆盖方案. 有孤点时返回 nullopt.
    optional<vector<pair<int,int>>> minimum_edge_cover() const;


    // 二分图最小点覆盖. 图有奇圈或自环时返回 nullopt.
    optional<vector<int>> minimum_bipartite_vertex_cover() const;


    // 按点编号贪心着色. color[u] 是颜色, 下标 0 空置. 有自环时返回 nullopt.
    optional<vector<int>> greedy_vertex_coloring() const;


    // 按原边编号给出边色. 无向简单图才支持这一查询.
    vector<int> edge_coloring() const;


    // 判断是否可平面嵌入. 无向简单图才支持这一查询.
    bool is_planar() const;
};

}  // namespace graph_oj
