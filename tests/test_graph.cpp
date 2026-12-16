#include "graph/graph.hpp"

#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <tuple>

using namespace graph_oj;


void require(bool condition, const char* description){
    if(condition) return;
    std::cerr << "FAIL: " << description << '\n';
    std::exit(1);
}


void test_traversal(){
    Graph g(6);
    g.add_edge(1,2);
    g.add_edge(1,3);
    g.add_edge(2,4);
    g.add_edge(5,6);
    require(g.vertex_count() == 6 && g.edge_count() == 4, "graph metadata");
    require(g.edge(2).u == 2 && g.edge(2).v == 4 && g.edge(2).w == 1, "edge insertion order");
    require(g.bfs(1) == vector<int>({-1,0,1,1,2,-1,-1}), "BFS distances");
    require(g.dfs(1) == vector<int>({1,2,4,3}), "DFS order");
    require(g.count_components() == 2 && g.count_components(1) == 3, "components and banned vertex");
    require(g.is_bipartite(), "forest is bipartite");
    g.add_edge(2,3);
    require(!g.is_bipartite(), "triangle prevents bipartition");
}


void test_shortest_paths(){
    Graph g(5,true);
    g.add_edge(1,2,4);
    g.add_edge(1,2,3);
    g.add_edge(1,3,8);
    g.add_edge(2,3,2);
    g.add_edge(3,4,1);
    require(g.dijkstra(1)[4] == 6 && g.dijkstra(1)[5] == INF, "Dijkstra and unreachable vertex");
    require(g.floyd()[1][4] == 6 && g.floyd()[4][1] == INF, "Floyd directed distances");
    require(g.floyd_bottleneck()[1][4] == 3, "bottleneck path");

    g.add_edge(2,4,-3);
    auto distance = g.bellman_ford(1);
    require(distance && (*distance)[4] == 0, "Bellman-Ford negative edge");
    auto all_distances = g.johnson();
    auto floyd_distances = g.floyd();
    require(all_distances && std::equal(all_distances->begin()+1,all_distances->end(),floyd_distances.begin()+1),
            "Johnson equals Floyd");
    g.add_edge(4,2,1);
    require(!g.bellman_ford(1) && !g.johnson(), "negative cycle");
    require(g.bellman_ford(5).has_value(), "unreachable negative cycle");

    Graph changes(4);
    for(auto [u,v,w] : vector<std::tuple<int,int,int>>{{1,2,2},{2,3,2},{2,4,1},{1,3,5},{3,4,3},{1,4,4}})
        changes.add_edge(u,v,w);
    require(changes.count_distance_changing_updates(1,5) == 17, "shortest path changes");
}


void test_spanning_trees(){
    DSU dsu(5);
    require(dsu.unite(1,2) && dsu.unite(2,3) && !dsu.unite(1,3), "DSU merge");
    require(dsu.find(1) == dsu.find(3) && dsu.find(1) != dsu.find(5), "DSU representatives");

    Graph g(4);
    g.add_edge(1,2,-2);
    g.add_edge(1,3,5);
    g.add_edge(2,3,1);
    g.add_edge(3,4,2);
    g.add_edge(2,4,4);
    require(g.prim() == 1 && g.kruskal() == 1, "minimum spanning tree");
    require(g.prim(true) == 11 && g.kruskal(true) == 11, "maximum spanning tree");
    Graph isolated(2);
    require(!isolated.prim() && !isolated.kruskal(), "disconnected spanning tree");
}


void test_decompositions(){
    Graph g(6);
    g.add_edge(1,2);
    g.add_edge(1,2);
    g.add_edge(2,3);
    g.add_edge(3,4);
    g.add_edge(4,5);
    g.add_edge(5,3);
    auto [points, bridges] = g.find_cuts_and_bridges();
    require(points == vector<int>({2,3}) && bridges == vector<int>({2}), "cuts and parallel edges");
    auto blocks = g.biconnected_components();
    for(auto& row : blocks) sort(row.begin(),row.end());
    sort(blocks.begin(),blocks.end());
    require(blocks == vector<vector<int>>({{1,2},{2,3},{3,4,5},{6}}), "vertex biconnected components");

    Graph digraph(5,true);
    digraph.add_edge(1,2);
    digraph.add_edge(2,1);
    digraph.add_edge(2,3);
    digraph.add_edge(1,3);
    digraph.add_edge(3,4);
    digraph.add_edge(4,3);
    digraph.add_edge(4,5);
    auto groups = digraph.strongly_connected_components();
    vector<int> group_of;
    auto dag = digraph.build_scc_dag(groups,group_of);
    auto order = Graph::topological_sort(dag);
    require(groups.size() == 3 && order.size() == 3, "SCC condensation DAG");
    require(group_of[1] == group_of[2] && group_of[3] == group_of[4] && group_of[2] != group_of[3], "SCC map");
    require(dag[group_of[1]].size() == 1, "deduplication in SCC DAG");
    require(digraph.topological_sort().empty(), "cyclic digraph");

    Graph dag_graph(4,true);
    dag_graph.add_edge(3,1);
    dag_graph.add_edge(1,2);
    dag_graph.add_edge(4,2);
    order = dag_graph.topological_sort();
    vector<int> pos(5);
    for(int i=0; i<static_cast<int>(order.size()); i++) pos[order[i]] = i;
    require(order.size() == 4 && pos[3] < pos[1] && pos[1] < pos[2] && pos[4] < pos[2], "valid topological order");
}


pair<int,int> edge_key(int u, int v, bool directed){
    if(!directed && u > v) swap(u,v);
    return {u,v};
}


void verify_trail(const Graph& g, const vector<int>& trail){
    std::map<pair<int,int>,int> left;
    for(int id=0; id<g.edge_count(); id++){
        const auto& e = g.edge(id);
        ++left[edge_key(e.u,e.v,g.is_directed())];
    }
    require(trail.size() == static_cast<std::size_t>(g.edge_count()+1), "Euler trail length");
    for(std::size_t i=1; i<trail.size(); i++)
        require(--left[edge_key(trail[i-1],trail[i],g.is_directed())] >= 0, "Euler trail uses each input edge once");
}


void test_euler(){
    Graph undirected(3);
    undirected.add_edge(1,2);
    undirected.add_edge(1,2);
    undirected.add_edge(2,2);
    verify_trail(undirected,undirected.euler_trail_undirected());
    Graph directed(4,true);
    directed.add_edge(1,2);
    directed.add_edge(2,1);
    directed.add_edge(1,3);
    auto trail = directed.euler_trail_directed();
    verify_trail(directed,trail);
    require(trail.front() == 1 && trail.back() == 3, "directed Euler endpoints");
    Graph split(4);
    split.add_edge(1,1);
    split.add_edge(4,4);
    require(split.euler_trail_undirected().empty(), "Euler disconnected edge components");
}


void verify_matching(const Graph& g, const vector<pair<int,int>>& pairs, std::size_t expected){
    std::set<pair<int,int>> edges;
    std::set<int> used;
    for(int id=0; id<g.edge_count(); id++) edges.insert(edge_key(g.edge(id).u,g.edge(id).v,false));
    require(pairs.size() == expected,"maximum matching size");
    for(auto [u,v] : pairs){
        require(edges.count(edge_key(u,v,false)) == 1,"matching uses input edges");
        require(used.insert(u).second && used.insert(v).second,"matching endpoints are disjoint");
    }
}


int brute_match(const vector<vector<int>>& adj, unsigned available){
    if(!available) return 0;
    int u = 0;
    while(!(available & (1U<<u))) ++u;
    available ^= 1U<<u;
    int best = brute_match(adj,available);
    for(int v : adj[u]) if(available & (1U<<v))
        best = max(best,1+brute_match(adj,available^(1U<<v)));
    return best;
}


void test_matching_and_cover(){
    Graph g(6);
    for(auto [u,v] : vector<pair<int,int>>{{1,4},{1,5},{2,4},{2,6},{3,6}}) g.add_edge(u,v);
    verify_matching(g,g.maximum_matching_pairs({1,2,3},{4,5,6}),3);
    verify_matching(g,g.hopcroft_karp({1,2,3},{4,5,6}),3);
    auto cover = g.minimum_bipartite_vertex_cover();
    require(cover && cover->size() == 3,"minimum bipartite vertex cover size");
    std::set<int> vertices(cover->begin(),cover->end());
    for(int id=0; id<g.edge_count(); id++)
        require(vertices.count(g.edge(id).u) || vertices.count(g.edge(id).v),"vertex cover hits all edges");

    Graph triangle(3);
    triangle.add_edge(1,2);
    triangle.add_edge(2,3);
    triangle.add_edge(3,1);
    require(!triangle.minimum_bipartite_vertex_cover(),"odd cycle prevents bipartite cover algorithm");
    auto edges = triangle.minimum_edge_cover();
    require(edges && edges->size() == 2,"minimum edge cover size");
    vertices.clear();
    for(auto [u,v] : *edges){
        vertices.insert(u);
        vertices.insert(v);
    }
    require(vertices.size() == 3,"edge cover hits all vertices");
    require(!Graph(1).minimum_edge_cover(),"isolated vertex has no edge cover");

    std::mt19937 random(193);
    for(int round=0; round<180; round++){
        constexpr int size = 8;
        Graph sample(size);
        vector<vector<int>> adj(size);
        for(int u=0; u<size; u++) for(int v=u+1; v<size; v++){
            if(random()%3 == 0) continue;
            sample.add_edge(u+1,v+1);
            adj[u].push_back(v);
            adj[v].push_back(u);
        }
        verify_matching(sample,sample.general_matching(),brute_match(adj,(1U<<size)-1));
    }
}


void verify_coloring(const Graph& g, int bound){
    auto edge_colors = g.edge_coloring();
    auto vertex_colors = g.greedy_vertex_coloring();
    require(edge_colors.size() == static_cast<std::size_t>(g.edge_count()), "one color per edge");
    require(vertex_colors.has_value(), "vertex coloring exists");
    vector<std::set<int>> used(g.vertex_count()+1);
    for(int id=0; id<g.edge_count(); id++){
        const Edge& e = g.edge(id);
        const int c = edge_colors[id];
        require(c >= 1 && c <= bound, "edge color bound");
        require(used[e.u].insert(c).second && used[e.v].insert(c).second,"incident edges have distinct colors");
        require((*vertex_colors)[e.u] != (*vertex_colors)[e.v],"adjacent vertices have distinct colors");
    }
}


void test_coloring_and_planarity(){
    Graph bipartite(6);
    for(int u=1; u<=3; u++) for(int v=4; v<=6; v++) bipartite.add_edge(u,v);
    verify_coloring(bipartite,3);
    require(!bipartite.is_planar(), "K3,3 is nonplanar");

    Graph cycle(5);
    for(int u=1; u<=5; u++) cycle.add_edge(u,u%5+1);
    verify_coloring(cycle,3);
    require(cycle.is_planar() && cycle.is_planar(), "cycle is planar on repeated calls");

    Graph disjoint(6);
    for(int u=1; u<=4; u++) for(int v=u+1; v<=4; v++) disjoint.add_edge(u,v);
    disjoint.add_edge(5,6);
    require(disjoint.is_planar(), "K4 and a disconnected edge are planar");
    Graph k5(5);
    for(int u=1; u<=5; u++) for(int v=u+1; v<=5; v++) k5.add_edge(u,v);
    verify_coloring(k5,5);
    require(!k5.is_planar(), "K5 is nonplanar");
}


void test_flow(){
    Graph g(4,true);
    g.add_edge(1,2,3);
    g.add_edge(1,3,2);
    g.add_edge(2,3,1);
    g.add_edge(2,4,2);
    g.add_edge(3,4,3);
    require(g.maximum_flow(1,4) == 5 && g.maximum_flow(1,4) == 5, "maximum flow is repeatable");
    require(g.maximum_flow(4,1) == 0,"flow with no path");
}


int main(){
    test_traversal();
    test_shortest_paths();
    test_spanning_trees();
    test_decompositions();
    test_euler();
    test_matching_and_cover();
    test_coloring_and_planarity();
    test_flow();
    std::cout << "All Graph API tests passed.\n";
}
