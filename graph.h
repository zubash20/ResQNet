// graph.h - adjacency matrix, Dijkstra, BFS, DFS, Prim, road closure
#ifndef GRAPH_H
#define GRAPH_H

#include "common.h"

class Graph {
public:
    int n;                          // number of locations
    string names[MAX_LOC];          // static arrays
    string types[MAX_LOC];
    int weight[MAX_LOC][MAX_LOC];   // minutes, 0 = no road
    bool closed[MAX_LOC][MAX_LOC];  // true = road blocked

    Graph() : n(0) {
        for (int i = 0; i < MAX_LOC; i++)
            for (int j = 0; j < MAX_LOC; j++) {
                weight[i][j] = 0;
                closed[i][j] = false;
            }
    }

    bool addLocation(const string& name, const string& type) {
        if (n >= MAX_LOC) return false;
        names[n] = name;
        types[n] = type;
        n++;
        return true;
    }

    bool valid(int i) const { return i >= 0 && i < n; }

    // Roads are two-way, so both cells are set.
    void setRoad(int a, int b, int minutes) {
        if (!valid(a) || !valid(b) || a == b) return;
        weight[a][b] = weight[b][a] = minutes;
        closed[a][b] = closed[b][a] = false;
    }

    // Travel time if the road exists and is open, otherwise 0.
    int road(int a, int b) const {
        return closed[a][b] ? 0 : weight[a][b];
    }

    bool setClosed(int a, int b, bool value) {
        if (!valid(a) || !valid(b) || weight[a][b] == 0) return false;
        closed[a][b] = closed[b][a] = value;
        return true;
    }

    // Closing a gate or block = closing every road that touches it.
    void setLocationClosed(int a, bool value) {
        for (int b = 0; b < n; b++) setClosed(a, b, value);
    }

    void openAll() {
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++) closed[i][j] = false;
    }

    // Dijkstra, O(V^2). parent[v] is the next step from v towards src.
    void dijkstra(int src, int dist[], int parent[]) const {
        bool done[MAX_LOC];
        for (int i = 0; i < n; i++) {
            dist[i] = INF;
            parent[i] = -1;
            done[i] = false;
        }
        dist[src] = 0;
        for (int step = 0; step < n; step++) {
            int u = -1;
            for (int i = 0; i < n; i++)
                if (!done[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u])) u = i;
            if (u == -1) break;      // the rest cannot be reached
            done[u] = true;
            for (int v = 0; v < n; v++) {
                int w = road(u, v);
                if (w > 0 && !done[v] && dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    parent[v] = u;
                }
            }
        }
    }

    // Prints the route from 'from' to the Dijkstra source.
    void printRoute(int from, const int parent[]) const {
        for (int v = from; v != -1; v = parent[v]) {
            cout << names[v];
            if (parent[v] != -1) cout << " -> ";
        }
        cout << endl;
    }

    // BFS: every location within k road-steps of src.
    void bfs(int src, int k) const {
        int level[MAX_LOC];
        for (int i = 0; i < n; i++) level[i] = -1;
        Queue q;
        q.enqueue(src);
        level[src] = 0;
        while (!q.isEmpty()) {
            int u = q.dequeue();
            cout << "  step " << level[u] << ": " << names[u] << endl;
            if (level[u] == k) continue;
            for (int v = 0; v < n; v++)
                if (road(u, v) > 0 && level[v] == -1) {
                    level[v] = level[u] + 1;
                    q.enqueue(v);
                }
        }
    }

    void dfs(int u, bool visited[]) const {
        visited[u] = true;
        for (int v = 0; v < n; v++)
            if (road(u, v) > 0 && !visited[v]) dfs(v, visited);
    }

    // Uses DFS to find locations cut off from src.
    void checkConnectivity(int src) const {
        bool visited[MAX_LOC];
        for (int i = 0; i < n; i++) visited[i] = false;
        dfs(src, visited);
        int cut = 0;
        for (int i = 0; i < n; i++)
            if (!visited[i]) {
                cout << "  CUT OFF: " << names[i] << endl;
                cut++;
            }
        if (cut == 0) cout << "  All locations are reachable from " << names[src] << ".\n";
    }

    // Prim's minimum spanning tree on the open roads.
    void prim() const {
        if (n == 0) return;
        bool inTree[MAX_LOC];
        int best[MAX_LOC], from[MAX_LOC];
        for (int i = 0; i < n; i++) {
            inTree[i] = false;
            best[i] = INF;
            from[i] = -1;
        }
        best[0] = 0;
        int total = 0;
        for (int step = 0; step < n; step++) {
            int u = -1;
            for (int i = 0; i < n; i++)
                if (!inTree[i] && best[i] < INF && (u == -1 || best[i] < best[u])) u = i;
            if (u == -1) {
                cout << "  Map is disconnected: the tree cannot include every location.\n";
                break;
            }
            inTree[u] = true;
            if (from[u] != -1) {
                cout << "  " << names[from[u]] << " - " << names[u] << " (" << best[u] << ")\n";
                total += best[u];
            }
            for (int v = 0; v < n; v++) {
                int w = road(u, v);
                if (w > 0 && !inTree[v] && w < best[v]) {
                    best[v] = w;
                    from[v] = u;
                }
            }
        }
        cout << "  Total cost: " << total << endl;
    }

    void showLocations() const {
        for (int i = 0; i < n; i++)
            cout << "  " << i << ". " << names[i] << " [" << types[i] << "]\n";
    }

    void showRoads() const {
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                if (weight[i][j] > 0)
                    cout << "  " << i << "-" << j << "  " << names[i] << " <-> " << names[j]
                         << " : " << weight[i][j] << " min"
                         << (closed[i][j] ? "  (CLOSED)" : "") << endl;
    }

    // Linear search by (part of) a name, ignoring capital letters.
    void searchByName(const string& text) const {
        string key = toLowerText(text);
        int found = 0;
        for (int i = 0; i < n; i++)
            if (toLowerText(names[i]).find(key) != string::npos) {
                cout << "  " << i << ". " << names[i] << " [" << types[i] << "]\n";
                found++;
            }
        if (found == 0) cout << "  No location found.\n";
    }
};

#endif
