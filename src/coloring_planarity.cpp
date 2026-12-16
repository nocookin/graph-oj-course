#include "graph/graph.hpp"

#include <set>

namespace graph_oj {
namespace {

using std::move;


using Endpoints = pair<int,int>;

// 原边放在前面, 补边放在后面
class BipartiteColoring {
private:
    int side_size = 0;
    vector<Endpoints> edges;
    vector<int> color;


    // 函数 01 - perfect_matching
    // 作用: 对一个正则二分多重图求完美匹配.
    // 输入: ids 为当前分支的边编号列表.
    // 输出: 按左点编号排列的右侧搭档数组.
    // Hopcroft-Karp 在正则二分多重图中求出一个完美匹配.
    // 输入当前正则图的边编号; 返回每个左点的右侧搭档, 用于一次拆出一种颜色.
    // 实现要点
    // 显式栈沿 BFS 层次找最短增广路, 避免长交替路压满递归栈.
    // path_left 存路径中的左点, path_right 存每个左点选中的右点.
    vector<int> perfect_matching(const vector<int>& ids) const {
        vector<vector<int>> adj(side_size);
        for(int id : ids) adj[edges[id].first].push_back(edges[id].second);
        vector<int> ml(side_size,-1), mr(side_size,-1), level(side_size), ptr(side_size);
        vector<int> path_left, path_right;

        while(true){
            fill(level.begin(),level.end(),-1);
            queue<int> q;
            for(int u=0;u<side_size;u++) if(ml[u]==-1){
                level[u]=0;
                q.push(u);
            }
            int shortest=INT_MAX;
            while(!q.empty()){
                int u=q.front();
                q.pop();
                int next=level[u]+1;
                if(next>=shortest) continue;
                for(int v : adj[u]){
                    int old=mr[v];
                    if(old==-1) shortest=next;
                    else if(level[old]==-1){
                        level[old]=next;
                        q.push(old);
                    }
                }
            }
            if(shortest==INT_MAX) return ml;
            fill(ptr.begin(),ptr.end(),0);


            for(int start=0;start<side_size;start++){
                if(ml[start]!=-1 || level[start]!=0) continue;
                path_left.clear();
                path_right.clear();
                path_left.push_back(start);
                while(!path_left.empty()){
                    int u=path_left.back();
                    if(ptr[u]==(int)adj[u].size()){
                        level[u]=-1;
                        path_left.pop_back();
                        if(!path_right.empty()) path_right.pop_back();
                        continue;
                    }
                    int v=adj[u][ptr[u]++], old=mr[v], next=level[u]+1;
                    if(old==-1 && next==shortest){
                        path_right.push_back(v);
                        for(int i=0;i<(int)path_left.size();i++){
                            ml[path_left[i]]=path_right[i];
                            mr[path_right[i]]=path_left[i];
                        }
                        break;
                    }
                    if(old!=-1 && next<shortest && level[old]==next){
                        path_right.push_back(v);
                        path_left.push_back(old);
                    }
                }
            }
        }
    }


    // 函数 02 - assign
    // 作用: 递归分解正则图, 并给各边写入颜色.
    // 输入: ids 为子图边编号, k 为当前度数, first 为最小可用颜色.
    // 输出: 无返回值; 把这组边的颜色写入 color.
    // k 正则子图使用 first 到 first+k-1. 奇度抽匹配, 偶度均分.
    // 将 k 正则子图染成 k 种颜色. 奇数度先移走一个匹配, 偶数度用欧拉回路交替分边.
    // 实现要点
    // 重边中只取一条
    void assign(vector<int> ids,int k,int first){
        if(k==1){
            for(int id : ids) color[id]=first;
            return;
        }
        if(k%2){
            auto match=perfect_matching(ids);
            vector<int> rest;
            rest.reserve(ids.size()-side_size);
            for(int id : ids){
                auto [u,v]=edges[id];
                if(match[u]==v){
                    match[u]=-1;
                    color[id]=first;
                }else rest.push_back(id);
            }
            assign(move(rest),k-1,first+1);
            return;
        }

        vector<int> halves[2];
        {
            vector<vector<pair<int,int>>> adj(2*side_size);
            for(int i=0;i<(int)ids.size();i++){
                auto [u,v]=edges[ids[i]];
                v+=side_size;
                adj[u].push_back({v,i});
                adj[v].push_back({u,i});
            }
            vector<char> used(ids.size(),false);
            vector<pair<int,int>> stack;
            for(int root=0;root<2*side_size;root++){
                if(adj[root].empty()) continue;
                int parity=0;
                stack.push_back({root,-1});
                while(!stack.empty()){
                    auto [u,previous]=stack.back();
                    while(!adj[u].empty()&&used[adj[u].back().second]) adj[u].pop_back();
                    if(adj[u].empty()){
                        stack.pop_back();
                        if(previous!=-1){
                            halves[parity].push_back(ids[previous]);
                            parity^=1;
                        }
                    }else{
                        auto [v,i]=adj[u].back();
                        adj[u].pop_back();
                        used[i]=true;
                        stack.push_back({v,i});
                    }
                }
            }
        }
        assign(move(halves[0]),k/2,first);
        assign(move(halves[1]),k/2,first+k/2);
    }

public:


    // 函数 03 - run
    // 作用: 正则化二分图并执行边染色.
    // 输入: original 为原边表, degree 为度数组, side 为两侧编号, delta 为最大度数.
    // 输出: 按输入顺序返回原边颜色.
    // 将同侧顶点分组(每组度数不超过 Delta), 再补成 Delta 正则多重图.
    // 合并同侧顶点并补边, 递归染色, 最后仅返回原始边对应的颜色.
    // 实现要点
    // 两边各只有一组时, 原边总数等于 delta, 每条边用一种颜色即可.
    vector<int> run(const vector<Endpoints>& original,const vector<int>& degree,
                    const vector<int>& side,int delta){
        vector<int> group(degree.size()), load[2];
        for(int u=0;u<(int)degree.size();u++) if(degree[u]){
            auto& row=load[side[u]];
            if(row.empty()||row.back()+degree[u]>delta) row.push_back(0);
            group[u]=(int)row.size()-1;
            row.back()+=degree[u];
        }
        side_size=max(load[0].size(),load[1].size());
        if(side_size==1){
            vector<int> result(original.size());
            iota(result.begin(),result.end(),1);
            return result;
        }
        for(auto& row : load) row.resize(side_size);
        for(auto [u,v] : original){
            if(side[u]) swap(u,v);
            edges.push_back({group[u],group[v]});
        }
        int i=0,j=0;
        while(i<side_size&&j<side_size){
            int count=min(delta-load[0][i],delta-load[1][j]);
            edges.insert(edges.end(),count,{i,j});
            load[0][i]+=count;
            load[1][j]+=count;
            if(load[0][i]==delta) i++;
            if(load[1][j]==delta) j++;
        }
        color.resize(edges.size());
        vector<int> ids(edges.size());
        iota(ids.begin(),ids.end(),0);
        assign(move(ids),delta,1);
        color.resize(original.size());
        return move(color);
    }
};


// 函数 04 - general_coloring
// 作用: 用 Vizing 扇形与双色交替路给一般图染色.
// 输入: n 为点数, edges 为原边表, delta 为最大度数.
// 输出: 按原边编号排列的颜色, 范围为 1..delta+1.
// 一般图 Vizing 扇形换色. 题目保证非二分图顶点数不超过 400.
// 一般图用扇形换色. 先尝试共同缺色; 若两端没有共同缺色, 再调整此前的边色.
// 实现要点
// 顶点, 颜色 -> 边号
// 局部函数 - missing
// 作用: 寻找顶点没有使用的一种颜色.
// 输入: u 为中心点或扇上端点.
// 输出: 一个可用的内部颜色编号, 从 0 开始.
// 返回顶点 u 当前缺失的一种颜色, 内部颜色编号从 0 开始.
// 局部函数 - remove
// 作用: 暂时清除一条边的颜色.
// 输入: id 为边编号.
// 输出: 无返回值; 归还两个端点的该颜色.
// 暂时撤销一条边的颜色, 并让两个端点重新可用该颜色.
// 局部函数 - place
// 作用: 给一条边赋予指定颜色.
// 输入: id 为边编号; c 为内部颜色编号.
// 输出: 无返回值; 同时更新两端的颜色占用表.
// 给边 id 赋颜色 c, 同时维护两个端点的颜色占用表.
// fan 存扇形中的边, vertices 存它们在中心 u 之外的端点, 相同下标互相对应.
// alpha 是中心的缺色; beta 是扇末端的缺色; x/c 用来追踪双色交替路径.
// 先一起擦除, 再换色, 避免覆盖另一条仍待处理的边.
vector<int> general_coloring(int n,const vector<Endpoints>& edges,int delta){
    int k=delta+1;
    vector<vector<int>> at(n,vector<int>(k,-1));
    vector<int> color(edges.size(),-1);


    auto missing = [&](int u){
        int c = 0;
        while(at[u][c] != -1) ++c;
        return c;
    };


    auto remove=[&](int id){
        int old=color[id];
        if(old<0) return;
        auto [u,v]=edges[id];
        at[u][old]=at[v][old]=-1;
        color[id]=-1;
    };


    auto place=[&](int id,int c){
        auto [u,v]=edges[id];
        color[id]=c;
        at[u][c]=at[v][c]=id;
    };

    for(int id=0;id<(int)edges.size();id++){
        auto [u,v]=edges[id];
        int common = 0;
        while(common < k && (at[u][common] != -1 || at[v][common] != -1)) ++common;
        if(common < k){
            place(id,common);
            continue;
        }
        vector<int> fan{id}, vertices{v};
        vector<char> seen(n,false);
        seen[v]=true;
        int beta;
        while(true){
            beta=missing(vertices.back());
            int next=at[u][beta];
            if(next==-1) break;
            auto [a,b]=edges[next];
            int x=a^b^u;
            if(seen[x]) break;
            seen[x]=true;
            fan.push_back(next);
            vertices.push_back(x);
        }

        int alpha=missing(u),x=u,c=beta;
        vector<pair<int,int>> path;
        while(at[x][c]!=-1){
            int next=at[x][c];
            auto [a,b]=edges[next];
            c^=alpha^beta;
            path.push_back({next,c});
            x^=a^b;
        }
        for(auto [next,new_color] : path) remove(next);
        for(auto [next,new_color] : path) place(next,new_color);
        int stop=0;
        while(at[vertices[stop]][beta]!=-1) stop++;
        vector<int> next_color;
        for(int i=1;i<=stop;i++) next_color.push_back(color[fan[i]]);
        next_color.push_back(beta);
        for(int i=0;i<=stop;i++) remove(fan[i]);
        for(int i=0;i<=stop;i++) place(fan[i],next_color[i]);
    }
    for(int& c : color) c++;
    return color;
}


// 函数 05 - edge_coloring
// 作用: 判断能否二分, 再选择对应的边染色办法.
// 输入: n 为点数; edges 为无向简单边表, 端点从 0 编号.
// 输出: 原边颜色序列, 二分图用 1..Delta, 一般图用 1..Delta+1.
// 判定二分图, 从而确定允许的最大颜色编号.
// 先检查能否二染色, 再选择二分图算法或一般图算法. 返回原边编号顺序的颜色.
vector<int> color_edges(int n,const vector<Endpoints>& edges){
    if(edges.empty()) return {};
    vector<vector<int>> adj(n);
    vector<int> degree(n),side(n,-1);
    for(auto [u,v] : edges){
        adj[u].push_back(v);
        adj[v].push_back(u);
        degree[u]++;
        degree[v]++;
    }
    int delta=*max_element(degree.begin(),degree.end());
    for(int root=0;root<n;root++) if(side[root]==-1){
        queue<int> q;
        q.push(root);
        side[root]=0;
        while(!q.empty()){
            int u=q.front();
            q.pop();
            for(int v : adj[u]){
                if(side[v]==-1){
                    side[v]=side[u]^1;
                    q.push(v);
                }else if(side[v]==side[u]){
                    return general_coloring(n,edges,delta);
                }
            }
        }
    }
    return BipartiteColoring().run(edges,degree,side,delta);
}


struct Interval {
    int low = 0, high = 0;
};

// 两组必须在 DFS 树的不同侧
struct ConflictPair {
    Interval left, right;
};

// from/to 是 DFS 定向后的端点; parent 是 DFS 父边; nesting 决定出边次序; ref 串联同一约束内的返祖边.
class Planarity {
private:
    int n;
    vector<vector<pair<int,int>>> adj;
    vector<vector<int>> out;
    vector<int> from,to,depth,parent,low,low2,nesting,ref,bottom,low_edge;
    vector<ConflictPair> stack;


    // 函数 01 - orient
    // 作用: 第一遍 DFS 给边定向, 并计算返回深度.
    // 输入: u 为当前搜索点.
    // 输出: 无返回值; 写入定向边, 低值和嵌套顺序.
    // DFS 定向并计算每条边的最早, 次早返回深度.
    // 将每条原边只定向一次. 树边向下, 非树边朝祖先, 并将低值传回父边.
    void orient(int u){
        int p=parent[u];
        for(auto [v,id] : adj[u]){
            if(from[id]) continue;
            from[id]=u; to[id]=v;
            out[u].push_back(id);
            low[id]=low2[id]=depth[u];
            if(depth[v] == -1){
                depth[v]=depth[u]+1;
                parent[v]=id;
                orient(v);
            }else{
                low[id]=depth[v];
            }
            nesting[id]=2*low[id]+(low2[id]<depth[u]);
            if(p){
                if(low[id]<low[p]){
                    low2[p]=min(low[p],low2[id]);
                    low[p]=low[id];
                }else if(low[id]>low[p]){
                    low2[p]=min(low2[p],low[id]);
                }else{
                    low2[p]=min(low2[p],low2[id]);
                }
            }
        }
    }


    // 函数 02 - conflict
    // 作用: 检查返祖边区间是否与当前分支冲突.
    // 输入: a 为约束区间; id 为待合并分支的边编号.
    // 输出: 有冲突返回 true, 否则返回 false.
    // 判断区间 a 是否与当前分支冲突, 需要放在另一侧才可嵌入.
    bool conflict(Interval a,int id) const {
        return a.high && low[a.high]>low[id];
    }


    // 函数 03 - merge_constraints
    // 作用: 尝试合并左右两侧的返祖边限制.
    // 输入: id 为当前边, p 为父边.
    // 输出: 可安排左右两侧返回 true; 遇到矛盾返回 false.
    // 合并当前分支的限制. 左右都冲突就无法嵌入.
    // bottom[id] 区分当前子树新加入与旧有的约束. 若左右交换也冲突, 则返回 false.
    bool merge_constraints(int id,int p){
        ConflictPair result;
        while((int)stack.size()>bottom[id]){
            auto q=stack.back();
            stack.pop_back();
            if(q.left.low) swap(q.left,q.right);
            if(q.left.low) return false;
            if(low[q.right.low]>low[p]){
                if(result.right.low) ref[result.right.low]=q.right.high;
                else result.right.high=q.right.high;
                result.right.low=q.right.low;
            }else{
                ref[q.right.low]=low_edge[p];
            }
        }
        while(!stack.empty() &&
              (conflict(stack.back().left,id)||conflict(stack.back().right,id))){
            auto q=stack.back();
            stack.pop_back();
            if(conflict(q.right,id)) swap(q.left,q.right);
            if(conflict(q.right,id)) return false;
            ref[result.right.low]=q.right.high;
            if(q.right.low) result.right.low=q.right.low;
            if(result.left.low) ref[result.left.low]=q.left.high;
            else result.left.high=q.left.high;
            result.left.low=q.left.low;
        }
        if(result.left.low||result.right.low) stack.push_back(result);
        return true;
    }


    // 函数 04 - trim
    // 作用: 回退时移除在父点结束的返祖边.
    // 输入: p 为当前子树的父边.
    // 输出: 无返回值; 更新约束栈及 ref 链接.
    // 回到父顶点, 删除已经结束的返祖边限制.
    // 回退到父点时移除结束于该父点的返祖边, 并保留仍延伸向祖先的约束.
    void trim(int p){
        int u=from[p];
        while(!stack.empty()){
            auto q=stack.back();
            int a=q.left.low,b=q.right.low;
            int earliest=a&&b ? min(low[a],low[b]) : low[a|b];
            if(earliest!=depth[u]) break;
            stack.pop_back();
        }
        if(!stack.empty()){
            auto& q=stack.back();
            while(q.left.high && to[q.left.high]==u) q.left.high=ref[q.left.high];
            if(!q.left.high && q.left.low){
                ref[q.left.low]=q.right.low;
                q.left.low=0;
            }
            while(q.right.high && to[q.right.high]==u) q.right.high=ref[q.right.high];
            if(!q.right.high && q.right.low){
                ref[q.right.low]=q.left.low;
                q.right.low=0;
            }
        }
        if(low[p]<depth[u]){
            int a=stack.back().left.high,b=stack.back().right.high;
            ref[p]=a && (!b || low[a]>low[b]) ? a:b;
        }
    }


    // 函数 05 - inspect
    // 作用: 第二遍 DFS, 检查当前分支的左右约束.
    // 输入: u 为当前检查的顶点.
    // 输出: 这支能满足约束返回 true, 有矛盾返回 false.
    // 第二遍 DFS 按嵌套顺序检查左, 右侧约束.
    // 按 nesting 检查出边. 当前分量的任意一支发现矛盾, 就向外返回 false.
    bool inspect(int u){
        int p=parent[u];
        for(int i=0;i<(int)out[u].size();i++){
            int id=out[u][i],v=to[id];
            bottom[id]=(int)stack.size();
            if(parent[v]==id){
                if(!inspect(v)) return false;
            }else{
                low_edge[id]=id;
                stack.push_back({{}, {id,id}});
            }
            if(low[id]<depth[u]){
                if(i==0) low_edge[p]=low_edge[id];
                else if(!merge_constraints(id,p)) return false;
            }
        }
        if(p) trim(p);
        return true;
    }

public:


    // 函数 06 - Planarity
    // 作用: 准备邻接表和两遍 DFS 用的数组.
    // 输入: n 为顶点数; m 为要存储的边数.
    // 输出: 构造待建边的平面性判定对象.
    Planarity(int n,int m):n(n),adj(n+1),out(n+1),from(m+1),to(m+1),
        depth(n+1,-1),parent(n+1),low(m+1),low2(m+1),nesting(m+1),
        ref(m+1),bottom(m+1),low_edge(m+1) {}


    // 函数 07 - add_edge
    // 作用: 存储原无向边供平面性判定使用.
    // 输入: u, v 为端点; id 为题解内的边编号.
    // 输出: 无返回值; 两个方向共用一个编号.
    void add_edge(int u,int v,int id){
        adj[u].push_back({v,id});
        adj[v].push_back({u,id});
    }


    // 函数 08 - check
    // 作用: 检查图的每个连通分量能否平面嵌入.
    // 输入: 当前建好的无向简单图.
    // 输出: 平面图返回 true, 否则返回 false.
    // Brandes Left-Right 判定. 所有 DFS 分量都必须通过.
    // 从所有 DFS 根分别检查, 所有分量通过才返回 true.
    bool check(){
        vector<int> roots;
        for(int u=1;u<=n;u++) if(depth[u]==-1){
            depth[u]=0;
            roots.push_back(u);
            orient(u);
        }
        for(auto& row : out) sort(row.begin(),row.end(),[&](int a,int b){
            return nesting[a]<nesting[b];
        });
        for(int root : roots) if(!inspect(root)) return false;
        return true;
    }
};

}  // namespace


void Graph::check_simple_undirected() const {
    if(directed) throw invalid_argument("a simple undirected graph is required");
    std::set<pair<int,int>> seen;
    for(const Edge& e : edges){
        if(e.u == e.v || !seen.emplace(min(e.u,e.v), max(e.u,e.v)).second)
            throw invalid_argument("a simple graph cannot have loops or parallel edges");
    }
}


vector<int> Graph::edge_coloring() const {
    check_simple_undirected();
    vector<Endpoints> endpoints;
    endpoints.reserve(m);
    for(const Edge& e : edges) endpoints.push_back({e.u - 1, e.v - 1});
    return color_edges(n, endpoints);
}


bool Graph::is_planar() const {
    check_simple_undirected();
    if(n >= 3 && m > 3LL*n - 6) return false;

    Planarity graph(n,m);
    for(int id=0; id<m; id++){
        const Edge& e = edges[id];
        graph.add_edge(e.u,e.v,id+1);
    }
    return graph.check();
}

}  // namespace graph_oj
