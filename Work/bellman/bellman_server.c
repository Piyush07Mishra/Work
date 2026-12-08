
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdarg.h>

#define PORT 8080
#define MAX 20
#define INF 1000000000
#define SIZE 60000

typedef struct {
    int u, v, w;
} Edge;

int n, m, source;
Edge edges[MAX * MAX];

int dist[MAX], parent[MAX];
char output[SIZE];
int pos = 0;

void add(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    pos += vsnprintf(output + pos, SIZE - pos, format, args);
    va_end(args);
}

void printTable()
{
    add("\n--------------------------------\n");
    add("Vertex\tDistance\tParent\n");
    add("--------------------------------\n");

    for (int i = 0; i < n; i++) {
        if (dist[i] == INF)
            add("%d\tINF\t\t", i);
        else
            add("%d\t%d\t\t", i, dist[i]);

        if (parent[i] == -1)
            add("NULL\n");
        else
            add("%d\n", parent[i]);
    }

    add("--------------------------------\n");
}

int readRequest(char *request)
{
    char *token = strtok(request, " \n");
    if (!token) return 0;
    n = atoi(token);

    token = strtok(NULL, " \n");
    if (!token) return 0;
    m = atoi(token);

    token = strtok(NULL, " \n");
    if (!token) return 0;
    source = atoi(token);

    if (n < 1 || n > MAX || m < 0 || m > MAX * MAX ||
        source < 0 || source >= n)
        return 0;

    for (int i = 0; i < m; i++) {
        token = strtok(NULL, " \n");
        if (!token) return 0;
        edges[i].u = atoi(token);

        token = strtok(NULL, " \n");
        if (!token) return 0;
        edges[i].v = atoi(token);

        token = strtok(NULL, " \n");
        if (!token) return 0;
        edges[i].w = atoi(token);

        if (edges[i].u < 0 || edges[i].u >= n ||
            edges[i].v < 0 || edges[i].v >= n)
            return 0;
    }

    return 1;
}

void bellmanFord()
{
    for (int i = 0; i < n; i++) {
        dist[i] = INF;
        parent[i] = -1;
    }

    dist[source] = 0;

    add("\n========== INITIAL MAP TABLE ==========\n");
    printTable();

    // V - 1 iterations
    for (int pass = 1; pass <= n - 1; pass++) {

        add("\n\n========== ITERATION %d ==========\n", pass);

        int updated = 0;

        for (int j = 0; j < m; j++) {

            int u = edges[j].u;
            int v = edges[j].v;
            int w = edges[j].w;

            add("\nChecking edge %d: %d -> %d (weight = %d)\n",
                j + 1, u, v, w);

            if (dist[u] == INF) {
                add("D[%d] = INF, so edge is skipped.\n", u);
                add("No update.\n");
            }
            else {
                int newDist = dist[u] + w;

                add("D[%d] > D[%d] + weight\n", v, u);
                add("%d > %d + (%d)\n",
                    dist[v] == INF ? INF : dist[v], dist[u], w);

                if (dist[v] > newDist) {
                    add("TRUE: Update required.\n");

                    dist[v] = newDist;
                    parent[v] = u;
                    updated = 1;

                    add("D[%d] = %d\n", v, dist[v]);
                    add("P[%d] = %d\n", v, u);
                }
                else {
                    add("FALSE: No update.\n");
                }
            }

            add("Map table after this edge:\n");
            printTable();
        }

        if (!updated) {
            add("\nNo distance changed in this iteration.\n");
            add("Further iterations are unnecessary.\n");
            break;
        }
    }

    // Vth iteration: negative cycle detection
    add("\n\n========== VTH ITERATION: NEGATIVE CYCLE CHECK ==========\n");

    int negativeCycle = 0;

    for (int j = 0; j < m; j++) {

        int u = edges[j].u;
        int v = edges[j].v;
        int w = edges[j].w;

        add("\nChecking edge %d: %d -> %d (weight = %d)\n",
            j + 1, u, v, w);

        if (dist[u] != INF && dist[v] > dist[u] + w) {
            add("D[%d] > D[%d] + weight is TRUE.\n", v, u);
            add("Further distance update is possible.\n");
            negativeCycle = 1;
        }
        else {
            add("No further relaxation possible.\n");
        }
    }

    add("\n========== FINAL RESULT ==========\n");

    if (negativeCycle) {
        add("NEGATIVE WEIGHT CYCLE DETECTED!\n");
        add("A reachable negative-weight cycle exists.\n");
    }
    else {
        add("No reachable negative-weight cycle detected.\n");
    }

    add("\nFinal Distance and Parent Table:\n");
    printTable();
}

int main()
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t addrLen = sizeof(clientAddr);

    char request[10000];
    int received = 0;

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        perror("Socket");
        return 1;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (struct sockaddr *)&serverAddr,
             sizeof(serverAddr)) < 0) {
        perror("Bind");
        close(serverSocket);
        return 1;
    }

    if (listen(serverSocket, 5) < 0) {
        perror("Listen");
        close(serverSocket);
        return 1;
    }

    printf("Bellman-Ford Server waiting on port %d...\n", PORT);

    clientSocket = accept(serverSocket,
                          (struct sockaddr *)&clientAddr,
                          &addrLen);

    if (clientSocket < 0) {
        perror("Accept");
        close(serverSocket);
        return 1;
    }

    while (received < (int)sizeof(request) - 1) {
        int bytes = recv(clientSocket, request + received,
                         sizeof(request) - received - 1, 0);

        if (bytes <= 0) break;
        received += bytes;
    }

    request[received] = '\0';

    if (!readRequest(request)) {
        strcpy(output, "Invalid graph input.\n");
        pos = strlen(output);
    }
    else {
        bellmanFord();
    }

    printf("%s", output);

    int sent = 0;
    while (sent < pos) {
        int bytes = send(clientSocket, output + sent,
                         pos - sent, 0);
        if (bytes <= 0) break;
        sent += bytes;
    }

    close(clientSocket);
    close(serverSocket);

    return 0;
}
