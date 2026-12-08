#include <stdio.h>
#include <limits.h>

#define V 5
#define E 7

struct Edge {
    int src, dest, weight;
};

void printDistances(int dist[]) {
    for (int i = 0; i < V; i++) {
        if (dist[i] == INT_MAX)
            printf("%-8s", "INF");
        else
            printf("%-8d", dist[i]);
    }

    printf("\n");
}

void printPath(int parent[], int vertex) {
    if (vertex == -1)
        return;

    printPath(parent, parent[vertex]);

    printf("%d", vertex);

    if (parent[vertex] != -1)
        printf(" -> ");
}

void bellmanFord(struct Edge edges[], int source) {
    int dist[V], parent[V];

    for (int i = 0; i < V; i++) {
        dist[i] = INT_MAX;
        parent[i] = -1;
    }

    dist[source] = 0;

    printf("BELLMAN-FORD SHORTEST PATH ALGORITHM\n");
    printf("Source Vertex: %d\n\n", source);

    printf("1. ITERATION-WISE DISTANCE MAP\n\n");
    printf("%-12s", "Iteration");

    for (int i = 0; i < V; i++)
        printf("%-8d", i);

    printf("\n");

    printf("%-12s", "Initial");
    printDistances(dist);

    for (int i = 1; i < V; i++) {
        int updated = 0;

        for (int j = 0; j < E; j++) {
            int u = edges[j].src;
            int v = edges[j].dest;
            int w = edges[j].weight;

            if (dist[u] != INT_MAX &&
                dist[u] + w < dist[v]) {

                dist[v] = dist[u] + w;
                parent[v] = u;
                updated = 1;
            }
        }

        printf("%-12d", i);
        printDistances(dist);

        if (!updated)
            break;
    }

    printf("\n2. FINAL SHORTEST-DISTANCE MAP WITH PATHS\n\n");
    printf("%-10s %-12s %s\n",
           "Vertex", "Distance", "Shortest Path");

    for (int i = 0; i < V; i++) {
        printf("%-10d", i);

        if (dist[i] == INT_MAX) {
            printf("%-12s No path\n", "INF");
        } else {
            printf("%-12d", dist[i]);
            printPath(parent, i);
            printf("\n");
        }
    }

    printf("\n3. EDGE PROCESSING ORDER\n\n");

    for (int i = 0; i < E; i++) {
        printf("%d -> %d (weight %d)",
               edges[i].src,
               edges[i].dest,
               edges[i].weight);

        if (i < E - 1)
            printf("\n");
    }

    printf("\n\nNEGATIVE CYCLE CHECK\n");

    for (int j = 0; j < E; j++) {
        int u = edges[j].src;
        int v = edges[j].dest;
        int w = edges[j].weight;

        if (dist[u] != INT_MAX &&
            dist[u] + w < dist[v]) {
            printf("Negative weight cycle detected.\n");
            return;
        }
    }

    printf("No negative weight cycle detected.\n");
}

int main() {
    struct Edge edges[E] = {
        {3, 4, 2},
        {4, 3, 1},
        {2, 4, 4},
        {0, 2, 5},
        {1, 2, -3},
        {0, 3, 8},
        {0, 1, 4}
    };

    int source = 0;

    bellmanFord(edges, source);

    return 0;
}
