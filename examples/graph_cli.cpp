#include "graph/graph.hpp"

#include <iostream>
#include <string>

using graph_oj::Graph;
using graph_oj::INF;
using std::cin;
using std::cout;
using std::string;
using std::vector;


int read_int(){
    int value;
    if(!(cin >> value)) throw std::invalid_argument("expected an integer");
    return value;
}


template<class T>
void print_row(const vector<T>& row, std::size_t first = 0){
    for(std::size_t i=first; i<row.size(); i++){
        if(i != first) cout << ' ';
        if(row[i] == INF) cout << "INF";
        else cout << row[i];
    }
    cout << '\n';
}


int main(int argc, char* argv[]){
    std::ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if(argc != 2){
        std::cerr << "usage: graph_cli COMMAND < input.txt\n";
        return 2;
    }

    try {
        const string command = argv[1];
        const int n = read_int();
        const int m = read_int();
        const int directed = read_int();
        if(m < 0 || (directed != 0 && directed != 1))
            throw std::invalid_argument("expected m >= 0 and directed equal to 0 or 1");

        Graph g(n,directed == 1);
        for(int i=0; i<m; i++){
            const int u = read_int();
            const int v = read_int();
            long long w;
            if(!(cin >> w)) throw std::invalid_argument("expected edge weight");
            g.add_edge(u,v,w);
        }

        if(command == "bfs") print_row(g.bfs(read_int()),1);
        else if(command == "dfs") print_row(g.dfs(read_int()));
        else if(command == "components") cout << g.count_components() << '\n';
        else if(command == "bipartite") cout << (g.is_bipartite() ? "YES" : "NO") << '\n';
        else if(command == "dijkstra") print_row(g.dijkstra(read_int()),1);
        else if(command == "bellman-ford"){
            auto dist = g.bellman_ford(read_int());
            if(dist) print_row(*dist,1);
            else cout << "NEGATIVE CYCLE\n";
        }else if(command == "floyd" || command == "bottleneck"){
            auto dist = command == "floyd" ? g.floyd() : g.floyd_bottleneck();
            for(int u=1; u<=n; u++) print_row(dist[u],1);
        }else if(command == "mst" || command == "maxst"){
            auto total = g.kruskal(command == "maxst");
            if(total) cout << *total << '\n';
            else cout << "DISCONNECTED\n";
        }else if(command == "cuts"){
            auto [points,bridges] = g.find_cuts_and_bridges();
            print_row(points);
            print_row(bridges);
        }else if(command == "blocks" || command == "scc"){
            auto groups = command == "scc" ? g.strongly_connected_components() : g.biconnected_components();
            cout << groups.size() << '\n';
            for(const auto& group : groups) print_row(group);
        }else if(command == "topo"){
            auto order = g.topological_sort();
            if(order.size() == static_cast<std::size_t>(n)) print_row(order);
            else cout << "CYCLE\n";
        }else if(command == "euler"){
            auto trail = g.is_directed() ? g.euler_trail_directed() : g.euler_trail_undirected();
            if(trail.empty()) cout << "NONE\n";
            else print_row(trail);
        }else if(command == "matching" || command == "edge-cover"){
            auto pairs = command == "matching"
                ? std::optional<vector<std::pair<int,int>>>{g.general_matching()}
                : g.minimum_edge_cover();
            if(!pairs) cout << "NONE\n";
            else {
                cout << pairs->size() << '\n';
                for(auto [u,v] : *pairs) cout << u << ' ' << v << '\n';
            }
        }else if(command == "vertex-cover" || command == "vertex-color"){
            auto result = command == "vertex-cover"
                ? g.minimum_bipartite_vertex_cover() : g.greedy_vertex_coloring();
            if(!result) cout << "NONE\n";
            else print_row(*result, command == "vertex-color" ? 1 : 0);
        }else if(command == "edge-color") print_row(g.edge_coloring());
        else if(command == "planar") cout << (g.is_planar() ? "YES" : "NO") << '\n';
        else if(command == "flow"){
            const int s = read_int();
            const int t = read_int();
            cout << g.maximum_flow(s,t) << '\n';
        }else throw std::invalid_argument("unknown command: " + command);
    }catch(const std::exception& e){
        std::cerr << "graph_cli: " << e.what() << '\n';
        return 2;
    }
}
