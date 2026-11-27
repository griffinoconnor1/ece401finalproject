#include <stdio.h>

#define NUM_NODES 100
#define INF 99999999

int adj[NUM_NODES][NUM_NODES];
int dist[NUM_NODES];
int visited[NUM_NODES];

void init_graph(void) {
    unsigned int s = 1234567U;
    for (int i = 0; i < NUM_NODES; i++) {
        for (int j = 0; j < NUM_NODES; j++) {
            if (i == j) {
                adj[i][j] = 0;
            } else {
                s = s * 1103515245U + 12345U;
                unsigned int r = (s >> 16) & 0xFFU;
                adj[i][j] = (r < 80U) ? (int)(r + 1U) : INF;
            }
        }
    }
}

int dijkstra(int src) {
    for (int i = 0; i < NUM_NODES; i++) {
        dist[i] = INF;
        visited[i] = 0;
    }
    dist[src] = 0;

    for (int count = 0; count < NUM_NODES - 1; count++) {
        int u = -1;
        int min_d = INF;
        for (int v = 0; v < NUM_NODES; v++) {
            if (!visited[v] && dist[v] <= min_d) {
                min_d = dist[v];
                u = v;
            }
        }
        if (u == -1 || min_d == INF) break;
        visited[u] = 1;

        for (int v = 0; v < NUM_NODES; v++) {
            if (!visited[v] && adj[u][v] != INF && dist[u] + adj[u][v] < dist[v]) {
                dist[v] = dist[u] + adj[u][v];
            }
        }
    }

    int sum = 0;
    for (int i = 0; i < NUM_NODES; i++) {
        if (dist[i] < INF) sum += dist[i];
    }
    return sum;
}

int main(void) {
    init_graph();
    volatile long total = 0;
    for (int rep = 0; rep < 3; rep++) {
        for (int src = 0; src < NUM_NODES; src++) {
            total += dijkstra(src);
        }
    }
    printf("%ld\n", total);
    return 0;
}
