#include "graph/graph.hpp"

namespace graph_oj {
namespace {

// 带花树内部用 0 基点号, -1 表示没有搭档或前驱.
class Blossom {
    const vector<vector<int>>& adj;
    int n;
    vector<int> mate, parent, base, stamp;
    vector<char> queued, in_blossom;
    int timestamp = 0;


    // 找两条交替树路径的公共花基.
    int find_base(int u, int v){
        ++timestamp;
        while(true){
            u = base[u];
            stamp[u] = timestamp;
            if(mate[u] == -1) break;
            u = parent[mate[u]];
        }
        while(stamp[base[v]] != timestamp) v = parent[mate[base[v]]];
        return base[v];
    }


    // 从一侧回溯到花基, 同时记录展开增广路径需要的前驱.
    void mark_path(int u, int root, int child){
        while(base[u] != root){
            in_blossom[base[u]] = true;
            in_blossom[base[mate[u]]] = true;
            parent[u] = child;
            child = mate[u];
            u = parent[mate[u]];
        }
    }


    // 从失配点 root 搜索一条增广路. 找到后直接翻转路径上的匹配.
    void augment(int root){
        fill(queued.begin(),queued.end(),false);
        fill(parent.begin(),parent.end(),-1);
        iota(base.begin(),base.end(),0);
        queue<int> q;
        q.push(root);
        queued[root] = true;

        while(!q.empty()){
            int u = q.front();
            q.pop();
            for(int v : adj[u]){
                if(base[u] == base[v] || mate[u] == v) continue;
                if(v == root || (mate[v] != -1 && parent[mate[v]] != -1)){
                    int flower = find_base(u,v);
                    fill(in_blossom.begin(),in_blossom.end(),false);
                    mark_path(u,flower,v);
                    mark_path(v,flower,u);
                    for(int x=0; x<n; x++){
                        if(!in_blossom[base[x]]) continue;
                        base[x] = flower;
                        if(!queued[x]){
                            queued[x] = true;
                            q.push(x);
                        }
                    }
                }else if(parent[v] == -1){
                    parent[v] = u;
                    if(mate[v] == -1){
                        for(int x=v; x!=-1; ){
                            int p = parent[x];
                            int next = mate[p];
                            mate[x] = p;
                            mate[p] = x;
                            x = next;
                        }
                        return;
                    }
                    int x = mate[v];
                    queued[x] = true;
                    q.push(x);
                }
            }
        }
    }

public:
    explicit Blossom(const vector<vector<int>>& adjacency)
        : adj(adjacency), n(static_cast<int>(adjacency.size())), mate(n,-1),
          parent(n), base(n), stamp(n), queued(n), in_blossom(n) {}


    vector<pair<int,int>> run(){
        for(int u=0; u<n; u++) if(mate[u] == -1) augment(u);
        vector<pair<int,int>> pairs;
        for(int u=0; u<n; u++) if(u < mate[u]) pairs.push_back({u+1, mate[u]+1});
        return pairs;
    }
};

}  // namespace


vector<pair<int,int>> Graph::general_matching() const {
    if(directed) throw invalid_argument("general_matching needs an undirected graph");
    vector<vector<int>> neighbors(n);
    for(const Edge& edge : edges){
        if(edge.u == edge.v) throw invalid_argument("matching needs a loopless graph");
        neighbors[edge.u-1].push_back(edge.v-1);
        neighbors[edge.v-1].push_back(edge.u-1);
    }
    return Blossom(neighbors).run();
}


optional<vector<pair<int,int>>> Graph::minimum_edge_cover() const {
    auto cover = general_matching();
    vector<char> covered(n+1);
    for(auto [u,v] : cover) covered[u] = covered[v] = true;
    for(int u=1; u<=n; u++){
        if(covered[u]) continue;
        if(adj[u].empty()) return nullopt;
        int v = adj[u].front().to;
        cover.push_back({u,v});
        covered[u] = covered[v] = true;
    }
    return cover;
}

}  // namespace graph_oj
