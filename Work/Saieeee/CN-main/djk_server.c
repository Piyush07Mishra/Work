#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX 100
#define INF 1000000000000LL

void printDistanceTable(int n, long long dist[], int visited[], int step) {
    printf("\nStep %d - Current distances\n", step);
    printf("+---------+------------------+----------------+\n");
    printf("| Router  | Distance from S  | Status         |\n");
    printf("+---------+------------------+----------------+\n");
    for (int i = 0; i < n; i++) {
        printf("| %-7d | ", i);
        if (dist[i] == INF) printf("%-16s | ", "INF");
        else printf("%-16lld | ", dist[i]);
        printf("%-14s |\n", visited[i] ? "Finalized" : "Unvisited");
    }
    printf("+---------+------------------+----------------+\n");
}

void printPath(int parent[], int vertex) {
    if (parent[vertex] == -1) { printf("%d", vertex); return; }
    printPath(parent, parent[vertex]);
    printf(" -> %d", vertex);
}

/* This is the original Dijkstra program, with its logic unchanged. */
int runDijkstra(void) {
    int n, source;
    long long graph[MAX][MAX], dist[MAX];
    int visited[MAX] = {0}, parent[MAX];

    printf("Enter number of routers (1-%d): ", MAX);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX) {
        printf("Invalid number of routers.\n"); return 1;
    }

    printf("\nEnter adjacency matrix:\n");
    printf("Use 0 for no direct link (except diagonal).\n");
    printf("All link weights must be non-negative.\n");

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (scanf("%lld", &graph[i][j]) != 1 || graph[i][j] < 0) {
                printf("Invalid matrix or negative weight.\n"); return 1;
            }
            if (i != j && graph[i][j] == 0) graph[i][j] = INF;
        }
    }

    printf("Enter source router (0-%d): ", n - 1);
    if (scanf("%d", &source) != 1 || source < 0 || source >= n) {
        printf("Invalid source router.\n"); return 1;
    }

    for (int i = 0; i < n; i++) { dist[i] = INF; parent[i] = -1; }
    dist[source] = 0;

    printf("\n====================================================\n");
    printf("          DIJKSTRA'S ALGORITHM - TRACE\n");
    printf("====================================================\n");
    printf("Source router: %d\n", source);
    printf("Formula: candidate = dist[u] + cost(u,v)\n");
    printf("Update if candidate < dist[v].\n");
    printDistanceTable(n, dist, visited, 0);

    for (int step = 1; step <= n; step++) {
        int u = -1;
        for (int i = 0; i < n; i++) {
            if (!visited[i] && (u == -1 || dist[i] < dist[u])) u = i;
        }

        printf("\n====================================================\n");
        printf("STEP %d\n", step);
        printf("====================================================\n");

        if (u == -1 || dist[u] == INF) {
            printf("No more reachable unvisited routers.\n"); break;
        }

        printf("Selected router: %d\n", u);
        printf("Current distance: dist[%d] = %lld\n", u, dist[u]);
        visited[u] = 1;

        printf("\nChecking links from router %d:\n", u);
        printf("Formula: candidate = dist[%d] + cost(%d,v)\n", u, u);
        printf("\n+------+----------+----------------+----------------+----------------+\n");
        printf("| To   | Link cost| Old dist[v]    | Candidate      | Result         |\n");
        printf("+------+----------+----------------+----------------+----------------+\n");

        for (int v = 0; v < n; v++) {
            if (v == u) continue;
            if (graph[u][v] == INF) {
                printf("| %-4d | %-8s | ", v, "No link");
                if (dist[v] == INF)
                    printf("%-14s | %-14s | %-14s |\n", "INF", "-", "Unchanged");
                else
                    printf("%-14lld | %-14s | %-14s |\n", dist[v], "-", "Unchanged");
                continue;
            }

            long long oldDistance = dist[v];
            long long candidate = dist[u] + graph[u][v];
            printf("| %-4d | %-8lld | ", v, graph[u][v]);
            if (oldDistance == INF) printf("%-14s | ", "INF");
            else printf("%-14lld | ", oldDistance);
            printf("%-14lld | ", candidate);

            if (!visited[v] && candidate < dist[v]) {
                dist[v] = candidate;
                parent[v] = u;
                printf("%-14s |\n", "UPDATED");
            } else if (visited[v]) printf("%-14s |\n", "Finalized");
            else printf("%-14s |\n", "Unchanged");
        }

        printf("+------+----------+----------------+----------------+----------------+\n");
        printDistanceTable(n, dist, visited, step);
    }

    printf("\n====================================================\n");
    printf("          FINAL SHORTEST DISTANCES\n");
    printf("====================================================\n");
    printf("+---------+------------------+\n");
    printf("| Router  | Shortest distance|\n");
    printf("+---------+------------------+\n");
    for (int i = 0; i < n; i++) {
        if (dist[i] == INF) printf("| %-7d | %-16s |\n", i, "Unreachable");
        else printf("| %-7d | %-16lld |\n", i, dist[i]);
    }
    printf("+---------+------------------+\n");

    printf("\n====================================================\n");
    printf("       SHORTEST PATHS AND TOTAL COSTS\n");
    printf("====================================================\n");
    for (int i = 0; i < n; i++) {
        printf("\nSource %d to Router %d:\n", source, i);
        if (dist[i] == INF) {
            printf("Shortest path: Unreachable\n");
            printf("Total cost: INF\n");
        } else {
            printf("Shortest path: ");
            printPath(parent, i);
            printf("\nTotal cost: %lld\n", dist[i]);
        }
    }
    return 0;
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    int server_fd, client_fd, opt = 1;
    struct sockaddr_in address;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt"); close(server_fd); return 1;
    }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind"); close(server_fd); return 1;
    }
    if (listen(server_fd, 1) < 0) {
        perror("listen"); close(server_fd); return 1;
    }

    printf("Dijkstra server listening on port %d...\n", PORT);
    printf("Run the client in another terminal.\n");

    client_fd = accept(server_fd, NULL, NULL);
    if (client_fd < 0) { perror("accept"); close(server_fd); return 1; }
    printf("Client connected.\n");

    /* Route the original program's scanf/printf through the client connection. */
    if (dup2(client_fd, STDIN_FILENO) < 0 ||
        dup2(client_fd, STDOUT_FILENO) < 0) {
        perror("dup2"); close(client_fd); close(server_fd); return 1;
    }
    close(client_fd);
    close(server_fd);
    return runDijkstra();
}

