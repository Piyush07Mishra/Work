#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <limits.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8080
#define MAXV 20
#define MAXE 200
#define INF 1000000000
#define INPUT_SIZE 10000
#define OUTPUT_SIZE 60000

struct Edge
{
    int src;
    int dest;
    int weight;
};


void appendf(char result[], size_t capacity,
             const char *format, ...)
{
    size_t length = strlen(result);

    if (length >= capacity - 1)
        return;

    va_list args;
    va_start(args, format);

    vsnprintf(result + length,
              capacity - length,
              format, args);

    va_end(args);
}


/* Print one vertex row; shared by intermediate and final tables. */
void append_table_row(char result[], size_t capacity, int vertex,
                      int distance, int parent)
{
    if (distance == INF)
        appendf(result, capacity, "%d\tINF\t\t", vertex);
    else
        appendf(result, capacity, "%d\t%d\t\t", vertex, distance);

    appendf(result, capacity, parent == -1 ? "NULL\n" : "%d\n", parent);
}


void display_table(char result[],
                   size_t capacity,
                   int n,
                   int distance[],
                   int parent[],
                   int pass)
{
    int i;

    appendf(result, capacity,
            "\nV-D-P TABLE AFTER PASS %d\n",
            pass);

    appendf(result, capacity,
            "Vertex\tDistance (D)\tPredecessor (P)\n");

    for (i = 0; i < n; i++)
    {
        append_table_row(result, capacity, i, distance[i], parent[i]);
    }
}


int relax_edge(char result[],
               size_t capacity,
               struct Edge edge,
               int distance[],
               int parent[],
               int edge_number,
               int pass)
{
    int u = edge.src;
    int v = edge.dest;
    long long candidate;

    (void)pass; /* Pass is already shown by bellman_ford(). */

    if (distance[u] == INF)
        return 0;

    candidate = (long long)distance[u] + edge.weight;

    if (candidate <= INT_MIN || candidate >= INF ||
        candidate >= distance[v])
        return 0;

    distance[v] = (int)candidate;
    parent[v] = u;

    appendf(result, capacity,
            "Edge %d (%d -> %d): D[%d] updated to %d\n",
            edge_number, u, v, v, distance[v]);

    return 1;
}

/* Print shortest path using predecessor array */
void print_path(char result[],
                size_t capacity,
                int parent[],
                int source,
                int destination,
                int n)
{
    int path[MAXV];
    int count = 0;
    int current = destination;
    int i;

    while (current != -1 && count < n)
    {
        path[count++] = current;

        if (current == source)
            break;

        current = parent[current];
    }

    if (count == 0 || path[count - 1] != source)
    {
        appendf(result, capacity,
                "No valid path\n");
        return;
    }

    for (i = count - 1; i >= 0; i--)
    {
        appendf(result, capacity, "%d", path[i]);

        if (i > 0)
            appendf(result, capacity, " -> ");
    }
}

/* Bellman-Ford algorithm */
void bellman_ford(int n,
                  int m,
                  struct Edge edges[],
                  int source,
                  char result[],
                  size_t capacity)
{
    int distance[MAXV];
    int parent[MAXV];

    int i, pass;
    int changed;
    int negative_cycle = 0;

    /* Initialize distances and predecessors */
    for (i = 0; i < n; i++)
    {
        distance[i] = INF;
        parent[i] = -1;
    }

    distance[source] = 0;

    appendf(result, capacity,
            "\nBELLMAN-FORD ALGORITHM\n");

    appendf(result, capacity,
            "Source Vertex = %d\n", source);

    appendf(result, capacity,
            "\nINITIAL V-D-P TABLE\n");

    display_table(result, capacity, n,
                  distance, parent, 0);

    /*
     * Bellman-Ford performs up to n-1 passes.
     * Every edge is checked during each pass.
     */
    for (pass = 1; pass <= n - 1; pass++)
    {
        changed = 0;

        appendf(result, capacity, "\nPASS %d\n", pass);

        for (i = 0; i < m; i++)
        {
            if (relax_edge(result, capacity, edges[i], distance,
                           parent, i + 1, pass))
                changed = 1;
        }

        if (!changed)
            appendf(result, capacity, "No distances updated.\n");

        /* Early termination if no relaxation occurred */
        if (!changed)
        {
            appendf(result, capacity,
                    "\nEarly termination: no further improvements "
                    "are possible.\n");
            break;
        }
    }

    /*
     * Negative-cycle check:
     * Check whether any reachable edge can still improve
     * its destination distance.
     */
    for (i = 0; i < m; i++)
    {
        int u = edges[i].src;
        int v = edges[i].dest;
        long long candidate;

        if (distance[u] == INF)
            continue;

        candidate = (long long)distance[u] + edges[i].weight;
        if (candidate < distance[v])
        {
            negative_cycle = 1;
            break;
        }
    }

    if (negative_cycle)
    {
        appendf(result, capacity, "\nNegative cycle exists.\n");

        return;
    }

    appendf(result, capacity, "\nNo negative cycle exists.\n");

    /* Final distance and predecessor table */
    appendf(result, capacity,
            "\nFINAL SHORTEST PATH TABLE\n"
            "Vertex\tDistance\tPredecessor\n");

    for (i = 0; i < n; i++)
        append_table_row(result, capacity, i, distance[i], parent[i]);

    /* Display shortest paths */
    appendf(result, capacity,
            "\nSHORTEST PATHS\n");

    for (i = 0; i < n; i++)
    {
        appendf(result, capacity,
                "\nPath from %d to %d: ", source, i);

        if (distance[i] == INF)
        {
            appendf(result, capacity,
                    "No path (unreachable)\n");
        }
        else
        {
            print_path(result, capacity, parent,
                       source, i, n);

            appendf(result, capacity,
                    "    Cost = %d\n", distance[i]);
        }
    }
}

int main(void)
{
    int sockfd;

    struct sockaddr_in server, client;
    socklen_t client_len;

    char buffer[INPUT_SIZE];
    char result[OUTPUT_SIZE];

    int n, m, source;
    int i;

    struct Edge edges[MAXE];

    /* Create UDP socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    /* Configure server address */
    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    /* Bind socket */
    if (bind(sockfd,
             (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(sockfd);
        return 1;
    }

    printf("Bellman-Ford UDP Server\n");
    printf("Waiting for client on port %d...\n", PORT);

    client_len = sizeof(client);

    /* Receive graph from client */
    ssize_t received = recvfrom(
        sockfd,
        buffer,
        sizeof(buffer) - 1,
        0,
        (struct sockaddr *)&client,
        &client_len
    );

    if (received < 0)
    {
        perror("recvfrom failed");
        close(sockfd);
        return 1;
    }

    buffer[received] = '\0';

    /* Parse number of vertices */
    char *token = strtok(buffer, " \t\r\n");

    if (token == NULL)
    {
        close(sockfd);
        return 1;
    }

    char *endptr;
    long value;

    errno = 0;
    value = strtol(token, &endptr, 10);

    if (errno != 0 || *endptr != '\0' ||
        value < 1 || value > MAXV)
    {
        snprintf(result, sizeof(result),
                 "Invalid number of vertices. Use 1-%d.\n", MAXV);

        sendto(sockfd, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client, client_len);

        close(sockfd);
        return 0;
    }

    n = (int)value;

    /* Parse number of edges */
    token = strtok(NULL, " \t\r\n");

    if (token == NULL)
    {
        snprintf(result, sizeof(result),
                 "Invalid input: missing number of edges.\n");

        sendto(sockfd, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client, client_len);

        close(sockfd);
        return 0;
    }

    errno = 0;
    value = strtol(token, &endptr, 10);

    if (errno != 0 || *endptr != '\0' ||
        value < 0 || value > MAXE)
    {
        snprintf(result, sizeof(result),
                 "Invalid number of edges. Use 0-%d.\n", MAXE);

        sendto(sockfd, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client, client_len);

        close(sockfd);
        return 0;
    }

    m = (int)value;

    /* Read edges */
    for (i = 0; i < m; i++)
    {
        int values[3];
        int j;

        for (j = 0; j < 3; j++)
        {
            token = strtok(NULL, " \t\r\n");

            if (token == NULL)
            {
                snprintf(result, sizeof(result),
                         "Invalid input: missing edge data.\n");

                sendto(sockfd, result, strlen(result) + 1, 0,
                       (struct sockaddr *)&client, client_len);

                close(sockfd);
                return 0;
            }

            errno = 0;
            value = strtol(token, &endptr, 10);

            if (errno != 0 || *endptr != '\0' ||
                value < INT_MIN || value > INT_MAX)
            {
                snprintf(result, sizeof(result),
                         "Invalid input: edge values must be integers.\n");

                sendto(sockfd, result, strlen(result) + 1, 0,
                       (struct sockaddr *)&client, client_len);

                close(sockfd);
                return 0;
            }

            values[j] = (int)value;
        }

        edges[i].src = values[0];
        edges[i].dest = values[1];
        edges[i].weight = values[2];

        if (edges[i].src < 0 || edges[i].src >= n ||
            edges[i].dest < 0 || edges[i].dest >= n)
        {
            snprintf(result, sizeof(result),
                     "Invalid edge: vertices must be between 0 and %d.\n",
                     n - 1);

            sendto(sockfd, result, strlen(result) + 1, 0,
                   (struct sockaddr *)&client, client_len);

            close(sockfd);
            return 0;
        }

        if (edges[i].weight <= -INF ||
            edges[i].weight >= INF)
        {
            snprintf(result, sizeof(result),
                     "Invalid edge weight: use values between "
                     "-%d and %d.\n", INF - 1, INF - 1);

            sendto(sockfd, result, strlen(result) + 1, 0,
                   (struct sockaddr *)&client, client_len);

            close(sockfd);
            return 0;
        }
    }

    /* Read source vertex */
    token = strtok(NULL, " \t\r\n");

    if (token == NULL)
    {
        snprintf(result, sizeof(result),
                 "Invalid input: missing source vertex.\n");

        sendto(sockfd, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client, client_len);

        close(sockfd);
        return 0;
    }

    errno = 0;
    value = strtol(token, &endptr, 10);

    if (errno != 0 || *endptr != '\0' ||
        value < 0 || value >= n)
    {
        snprintf(result, sizeof(result),
                 "Invalid source vertex. Use 0 to %d.\n", n - 1);

        sendto(sockfd, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client, client_len);

        close(sockfd);
        return 0;
    }

    source = (int)value;

    /* Prepare output */
    result[0] = '\0';

    appendf(result, sizeof(result),
            "INPUT NETWORK\n"
            "Number of vertices = %d\n"
            "Number of edges = %d\n"
            "Source vertex = %d\n"
            "\nEdge List (Source Destination Cost)\n",
            n, m, source);

    for (i = 0; i < m; i++)
    {
        appendf(result, sizeof(result),
                "%d\t%d\t%d\n",
                edges[i].src,
                edges[i].dest,
                edges[i].weight);
    }

    /* Run Bellman-Ford */
    bellman_ford(n, m, edges, source,
                 result, sizeof(result));

    /* Send result to client */
    if (sendto(sockfd,
               result,
               strlen(result) + 1,
               0,
               (struct sockaddr *)&client,
               client_len) < 0)
    {
        perror("sendto failed");
    }
    else
    {
        printf("Simulation completed.\n");
        printf("Result sent to client.\n");
    }

    close(sockfd);

    return 0;
}