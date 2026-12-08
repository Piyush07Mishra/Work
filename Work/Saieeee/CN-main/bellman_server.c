#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080
#define MAX_CLIENTS 1

#define MAXV 100
#define MAXE 10000
#define INF 1000000000000LL

struct Edge {
    int src;
    int dest;
    long long weight;
};

/* Print current distance and predecessor tables */
void printDistanceTable(int V, long long dist[],
                        int parent[], int round) {
    printf("\nDistances after Round %d\n", round);

    printf("+---------+------------------+------------+\n");
    printf("| Router  | Distance from S  | Parent     |\n");
    printf("+---------+------------------+------------+\n");

    for (int i = 0; i < V; i++) {
        printf("| %-7d | ", i);

        if (dist[i] == INF)
            printf("%-16s | ", "INF");
        else
            printf("%-16lld | ", dist[i]);

        if (parent[i] == -1)
            printf("%-10s |\n", "-");
        else
            printf("%-10d |\n", parent[i]);
    }

    printf("+---------+------------------+------------+\n");
}

/* Print path recursively in source-to-destination order */
void printPath(int parent[], int vertex) {
    if (parent[vertex] == -1) {
        printf("%d", vertex);
        return;
    }

    printPath(parent, parent[vertex]);
    printf(" -> %d", vertex);
}

int runBellmanFord(void) {
    int V, E, source;
    struct Edge edges[MAXE];
    long long dist[MAXV];
    int parent[MAXV];

    printf("Enter number of routers and links: ");

    if (scanf("%d %d", &V, &E) != 2 ||
        V < 1 || V > MAXV || E < 0 || E > MAXE) {
        printf("Invalid number of routers or links.\n");
        return 1;
    }

    printf("\nEnter each directed link as:\n");
    printf("source destination weight\n");
    printf("Router IDs must be from 0 to %d.\n", V - 1);

    for (int i = 0; i < E; i++) {
        if (scanf("%d %d %lld",
                  &edges[i].src,
                  &edges[i].dest,
                  &edges[i].weight) != 3) {
            printf("Invalid edge input.\n");
            return 1;
        }

        if (edges[i].src < 0 || edges[i].src >= V ||
            edges[i].dest < 0 || edges[i].dest >= V) {
            printf("Invalid router ID in edge %d.\n", i + 1);
            return 1;
        }
    }

    printf("\nEnter source router (0-%d): ", V - 1);

    if (scanf("%d", &source) != 1 ||
        source < 0 || source >= V) {
        printf("Invalid source router.\n");
        return 1;
    }

    /* Initialize distances and parents */
    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        parent[i] = -1;
    }

    dist[source] = 0;

    printf("\n============================================================\n");
    printf("             BELLMAN-FORD ALGORITHM TRACE\n");
    printf("============================================================\n");

    printf("\nRelaxation formula:\n");
    printf("candidate = dist[u] + weight(u,v)\n");
    printf("If dist[u] != INF and candidate < dist[v]:\n");
    printf("    dist[v] = candidate; parent[v] = u\n");

    printDistanceTable(V, dist, parent, 0);

    /* Relax every edge V-1 times */
    for (int round = 1; round <= V - 1; round++) {
        int changed = 0;

        printf("\n============================================================\n");
        printf("ROUND %d\n", round);
        printf("============================================================\n");

        printf("\n+------+-----------+-----------+--------+--------------+--------------+--------------+\n");
        printf("| Edge | From (u)  | To (v)    | Weight | Old dist[v]  | Candidate    | Result       |\n");
        printf("+------+-----------+-----------+--------+--------------+--------------+--------------+\n");

        for (int i = 0; i < E; i++) {
            int u = edges[i].src;
            int v = edges[i].dest;
            long long w = edges[i].weight;

            printf("| %-4d | %-9d | %-9d | %-6lld | ", i + 1, u, v, w);

            if (dist[u] == INF) {
                printf("%-12s | %-12s | %-12s |\n",
                       "INF", "-", "Skipped");
                continue;
            }

            long long oldDistance = dist[v];
            long long candidate = dist[u] + w;

            if (oldDistance == INF)
                printf("%-12s | ", "INF");
            else
                printf("%-12lld | ", oldDistance);

            printf("%-12lld | ", candidate);

            if (candidate < dist[v]) {
                dist[v] = candidate;
                parent[v] = u;
                changed = 1;

                printf("%-12s |\n", "UPDATED");
            } else {
                printf("%-12s |\n", "Unchanged");
            }
        }

        printf("+------+-----------+-----------+--------+--------------+--------------+--------------+\n");

        printDistanceTable(V, dist, parent, round);

        if (!changed) {
            printf("\nNo distance changed in this round.\n");
            printf("Early stopping: another round is unnecessary.\n");
            break;
        }
    }

    /* Extra pass: detect a reachable negative-weight cycle */
    printf("\n============================================================\n");
    printf("       NEGATIVE-WEIGHT CYCLE DETECTION\n");
    printf("============================================================\n");

    printf("Checking whether any edge can still improve a distance.\n");
    printf("Formula: dist[u] + weight(u,v) < dist[v]\n\n");

    int negativeCycle = 0;

    printf("+------+-----------+-----------+--------+--------------+--------------+\n");
    printf("| Edge | From (u)  | To (v)    | Weight | Candidate    | Result       |\n");
    printf("+------+-----------+-----------+--------+--------------+--------------+\n");

    for (int i = 0; i < E; i++) {
        int u = edges[i].src;
        int v = edges[i].dest;
        long long w = edges[i].weight;

        if (dist[u] == INF) {
            printf("| %-4d | %-9d | %-9d | %-6lld | %-12s | %-12s |\n",
                   i + 1, u, v, w, "-", "Skipped");
            continue;
        }

        long long candidate = dist[u] + w;

        printf("| %-4d | %-9d | %-9d | %-6lld | %-12lld | ",
               i + 1, u, v, w, candidate);

        if (candidate < dist[v]) {
            printf("%-12s |\n", "IMPROVABLE");
            negativeCycle = 1;
        } else {
            printf("%-12s |\n", "Unchanged");
        }
    }

    printf("+------+-----------+-----------+--------+--------------+--------------+\n");

    if (negativeCycle) {
        printf("\nNEGATIVE-WEIGHT CYCLE DETECTED!\n");
        printf("Shortest paths are not well-defined for affected destinations.\n");
        printf("Path reconstruction is skipped because distances may keep decreasing.\n");
        return 0;
    }

    printf("\nNo reachable negative-weight cycle detected.\n");

    /* Print final shortest distances */
    printf("\n============================================================\n");
    printf("             FINAL SHORTEST DISTANCES\n");
    printf("============================================================\n");

    printf("+---------+------------------+\n");
    printf("| Router  | Shortest distance|\n");
    printf("+---------+------------------+\n");

    for (int i = 0; i < V; i++) {
        if (dist[i] == INF)
            printf("| %-7d | %-16s |\n", i, "Unreachable");
        else
            printf("| %-7d | %-16lld |\n", i, dist[i]);
    }

    printf("+---------+------------------+\n");

    /* Print shortest paths and costs */
    printf("\n============================================================\n");
    printf("          SHORTEST PATHS AND TOTAL COSTS\n");
    printf("============================================================\n");

    for (int i = 0; i < V; i++) {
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
    int server_fd, client_fd;
    struct sockaddr_in address;
    int opt = 1;
    socklen_t address_len = sizeof(address);

    /* Send every printf prompt/output immediately to the TCP client. */
    setvbuf(stdout, NULL, _IONBF, 0);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("Bellman-Ford TCP server listening on port %d...\n", PORT);
    printf("Waiting for a client connection...\n");

    client_fd = accept(server_fd, (struct sockaddr *)&address, &address_len);
    if (client_fd < 0) {
        perror("accept");
        close(server_fd);
        return 1;
    }

    printf("Client connected. Running Bellman-Ford for this client.\n");
    close(server_fd);

    if (dup2(client_fd, STDIN_FILENO) < 0 ||
        dup2(client_fd, STDOUT_FILENO) < 0) {
        perror("dup2");
        close(client_fd);
        return 1;
    }
    close(client_fd);

    return runBellmanFord();
}

