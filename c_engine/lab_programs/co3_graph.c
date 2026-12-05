#include <stdio.h>

#define V 5
#define INF 99999

int adjMatrix[V][V] = {
    {0, 4, 2, 0, 0},
    {4, 0, 1, 5, 0},
    {2, 1, 0, 0, 7},
    {0, 5, 0, 0, 2},
    {0, 0, 7, 2, 0}
};

// 1. Breadth-First Search (BFS) using Queue
void bfs(int start) {
    int visited[V] = {0};
    int queue[V], front = 0, rear = 0;

    visited[start] = 1;
    queue[rear++] = start;

    printf("BFS Order: ");
    while (front < rear) {
        int u = queue[front++];
        printf("V%d ", u);

        for (int v = 0; v < V; v++) {
            if (adjMatrix[u][v] > 0 && !visited[v]) {
                visited[v] = 1;
                queue[rear++] = v;
            }
        }
    }
    printf("\n");
}

// 2. Depth-First Search (DFS) using Recursion
void dfsHelper(int u, int visited[]) {
    visited[u] = 1;
    printf("V%d ", u);

    for (int v = 0; v < V; v++) {
        if (adjMatrix[u][v] > 0 && !visited[v]) {
            dfsHelper(v, visited);
        }
    }
}

void dfs(int start) {
    int visited[V] = {0};
    printf("DFS Order: ");
    dfsHelper(start, visited);
    printf("\n");
}

// 3. Dijkstra's Shortest Path
void dijkstra(int start) {
    int dist[V], visited[V];
    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        visited[i] = 0;
    }
    dist[start] = 0;

    for (int count = 0; count < V - 1; count++) {
        int u = -1, min = INF;
        for (int i = 0; i < V; i++) {
            if (!visited[i] && dist[i] < min) {
                min = dist[i];
                u = i;
            }
        }
        if (u == -1) break;
        visited[u] = 1;

        for (int v = 0; v < V; v++) {
            if (!visited[v] && adjMatrix[u][v] > 0 &&
                dist[u] + adjMatrix[u][v] < dist[v]) {
                dist[v] = dist[u] + adjMatrix[u][v];
            }
        }
    }

    printf("Shortest Distances from V%d:\n", start);
    for (int i = 0; i < V; i++) {
        printf("V%d -> %d\n", i, dist[i]);
    }
}

int main(void) {
    bfs(0);
    dfs(0);
    dijkstra(0);
    return 0;
}
