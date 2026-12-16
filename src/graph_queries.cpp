#include "graph/graph.hpp"

namespace graph_oj {

vector<int> Graph::topological_sort() const {
    if(!directed) throw invalid_argument("topological_sort needs a directed graph");
    vector<vector<int>> dag(n);
    for(const Edge& e : edges) dag[e.u-1].push_back(e.v-1);
    auto order = topological_sort(dag);
    for(int& u : order) ++u;
    return order;
}


optional<vector<int>> Graph::greedy_vertex_coloring() const {
    if(directed) throw invalid_argument("vertex coloring needs an undirected graph");
    vector<int> color(n+1), seen(n+1);
    for(int u=1; u<=n; u++){
        for(const AdjEdge& e : adj[u]){
            if(e.to == u) return nullopt;
            if(color[e.to]) seen[color[e.to]] = u;
        }
        int c = 1;
        while(seen[c] == u) ++c;
        color[u] = c;
    }
    return color;
}


// 先找最大匹配. 再从失配左点沿交替路径走, 取未访问的左点和已访问的右点.
optional<vector<int>> Graph::minimum_bipartite_vertex_cover() const {
    if(directed) throw invalid_argument("vertex cover needs an undirected graph");
    vector<int> side(n+1, -1), left, right;
    queue<int> q;
    for(int root=1; root<=n; root++){
        if(side[root] != -1) continue;
        side[root] = 0;
        q.push(root);
        while(!q.empty()){
            int u = q.front();
            q.pop();
            (side[u] == 0 ? left : right).push_back(u);
            for(const AdjEdge& e : adj[u]){
                if(side[e.to] == side[u]) return nullopt;
                if(side[e.to] != -1) continue;
                side[e.to] = 1-side[u];
                q.push(e.to);
            }
        }
    }

    vector<int> mate(n+1);
    for(auto [u,v] : hopcroft_karp(left,right)){
        mate[u] = v;
        mate[v] = u;
    }
    vector<char> reached(n+1, false);
    for(int u : left){
        if(mate[u]) continue;
        reached[u] = true;
        q.push(u);
    }
    while(!q.empty()){
        int u = q.front();
        q.pop();
        for(const AdjEdge& e : adj[u]){
            int v = e.to;
            if(mate[u] == v || reached[v]) continue;
            reached[v] = true;
            if(mate[v] && !reached[mate[v]]){
                reached[mate[v]] = true;
                q.push(mate[v]);
            }
        }
    }

    vector<int> cover;
    for(int u=1; u<=n; u++)
        if(side[u] == static_cast<int>(reached[u])) cover.push_back(u);
    return cover;
}

}  // namespace graph_oj
