#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8081
#define MAXV 10
#define INF 999
#define OUTPUT_SIZE 24000

void append(char output[], const char text[])
{
    size_t used = strlen(output);

    if (used < OUTPUT_SIZE - 1)
    {
        snprintf(output + used, OUTPUT_SIZE - used, "%s", text);
    }
}

/* Display one row of the distance table */
void show_distance_row(
    char output[],
    int n,
    int dist[],
    int permanent[],
    int parent[],
    int fixed_vertex)
{
    char line[256];

    /* First column: */
    if (fixed_vertex == -1)
    {
        snprintf(line, sizeof(line), "%-14s", "Initial");
    }
    else if (parent[fixed_vertex] == -1)
    {
        snprintf(line, sizeof(line), "%-14c",
                 'A' + fixed_vertex);
    }
    else
    {
        snprintf(line, sizeof(line), "%c (%c)%-9s",
                 'A' + fixed_vertex,
                 'A' + parent[fixed_vertex],
                 "");
    }

    append(output, line);

    /* Remaining columns: */
    for (int j = 0; j < n; j++)
    {
        if (dist[j] == INF)
        {
            snprintf(line, sizeof(line), "%10s", "INF");
        }
        else if (permanent[j])
        {
            snprintf(line, sizeof(line), "%d", dist[j]);

            char value[32];
            snprintf(value, sizeof(value), "%10s", "");
            snprintf(value, sizeof(value), "%9s%d]", "[", dist[j]);

            append(output, value);
            continue;
        }
        else
        {
            snprintf(line, sizeof(line), "%10d", dist[j]);
        }

        append(output, line);
    }

    append(output, "\n");
}

/* Dijkstra's shortest-path algorithm */
void dijkstra(
    int n,
    int graph[MAXV][MAXV],
    int source,
    char output[])
{
    int dist[MAXV];
    int parent[MAXV];
    int permanent[MAXV] = {0};

    char line[256];

    /* Initialize all distances and predecessors */
    for (int i = 0; i < n; i++)
    {
        dist[i] = INF;
        parent[i] = -1;
    }

    dist[source] = 0;

    /*
       Initialize neigbour distances
    */
    for (int v = 0; v < n; v++)
    {
        if (v != source && graph[source][v] != INF)
        {
            dist[v] = graph[source][v];
            parent[v] = source;
        }
    }

    append(output,
           "\n========== DIJKSTRA DISTANCE TABLE ==========\n");

    snprintf(line, sizeof(line),
             "Source vertex: %c\n", 'A' + source);
    append(output, line);

    /* Print table headings */
    append(output, "\nFixed vertex  ");

    for (int j = 0; j < n; j++)
    {
        snprintf(line, sizeof(line), "%10c", 'A' + j);
        append(output, line);
    }

    append(output, "\n");

    /* Initial row */
    show_distance_row(
        output, n, dist, permanent, parent, -1);

    int step = 0;

    while (step < n)
    {
        int u = -1;
        int minimum = INF;

        /* Find the non-permanent vertex with minimum distance */
        for (int i = 0; i < n; i++)
        {
            if (!permanent[i] && dist[i] < minimum)
            {
                minimum = dist[i];
                u = i;
            }
        }

        /* Stop if no reachable vertices remain */
        if (u == -1)
        {
            append(output,
                   "\nNo more reachable vertices. Stopping.\n");
            break;
        }

       
        permanent[u] = 1;
        step++;

        snprintf(line, sizeof(line),
                 "\nIteration %d: Distance to %c is fixed at [%d]\n",
                 step, 'A' + u, dist[u]);
        append(output, line);

      
        for (int v = 0; v < n; v++)
        {
            if (permanent[v] ||
                graph[u][v] == INF ||
                v == u)
            {
                continue;
            }

            int new_distance = dist[u] + graph[u][v];

            if (new_distance < dist[v])
            {
                dist[v] = new_distance;
                parent[v] = u;
            }
        }

    
        show_distance_row(
            output, n, dist, permanent, parent, u);
    }

    append(output,
           "\n========== FINAL SHORTEST PATHS ==========\n");

    for (int i = 0; i < n; i++)
    {
        if (dist[i] == INF)
        {
            snprintf(line, sizeof(line),
                     "%c: Unreachable\n", 'A' + i);
            append(output, line);
            continue;
        }

        int path[MAXV];
        int count = 0;
        int current = i;

        while (current != -1 && count < n)
        {
            path[count++] = current;
            current = parent[current];
        }

        snprintf(line, sizeof(line),
                 "\nDestination %c, Distance = %d\nPath: ",
                 'A' + i, dist[i]);
        append(output, line);

        for (int j = count - 1; j >= 0; j--)
        {
            snprintf(line, sizeof(line), "%c",
                     'A' + path[j]);
            append(output, line);

            if (j > 0)
            {
                append(output, " -> ");
            }
        }

        append(output, "\n");
    }
}

/* UDP server */
int main(void)
{
    int sockfd;
    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);

    char buffer[2048];
    static char output[OUTPUT_SIZE];

    int n, source;
    int graph[MAXV][MAXV];

    /* Create UDP socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    /* Bind server to port */
    if (bind(sockfd, (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(sockfd);
        return 1;
    }

    printf("Dijkstra UDP server running on port %d...\n", PORT);

    /* Receive input from client */
    ssize_t received = recvfrom(
        sockfd,
        buffer,
        sizeof(buffer) - 1,
        0,
        (struct sockaddr *)&client,
        &client_len);

    if (received < 0)
    {
        perror("recvfrom failed");
        close(sockfd);
        return 1;
    }

    buffer[received] = '\0';
    output[0] = '\0';

    char *token = strtok(buffer, " \t\r\n");

    if (!token)
    {
        append(output, "Invalid input.\n");
    }
    else
    {
        n = atoi(token);

        if (n < 1 || n > MAXV)
        {
            snprintf(output, sizeof(output),
                     "Invalid vertex count. Use 1-%d.\n", MAXV);
        }
        else
        {
            int valid = 1;

            /* Read the cost matrix */
            for (int i = 0; i < n && valid; i++)
            {
                for (int j = 0; j < n; j++)
                {
                    token = strtok(NULL, " \t\r\n");

                    if (!token)
                    {
                        valid = 0;
                        break;
                    }

                    graph[i][j] = atoi(token);

                    if (graph[i][j] < 0)
                    {
                        valid = 0;
                        break;
                    }
                }
            }

            /* Read source vertex */
            token = valid ? strtok(NULL, " \t\r\n") : NULL;

            if (!valid || !token)
            {
                snprintf(output, sizeof(output),
                         "Invalid input or negative edge weight.\n");
            }
            else
            {
                source = atoi(token);

                if (source < 0 || source >= n)
                {
                    snprintf(output, sizeof(output),
                             "Invalid source vertex.\n");
                }
                else
                {
                    append(output, "Input received successfully.\n");

                    dijkstra(n, graph, source, output);
                }
            }
        }
    }

    /* Send the complete simulation to the client */
    if (sendto(sockfd, output, strlen(output) + 1, 0,
               (struct sockaddr *)&client, client_len) < 0)
    {
        perror("sendto failed");
    }

    printf("Simulation sent to client.\n");

    close(sockfd);
    return 0;
}
