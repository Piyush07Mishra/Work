
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX 10
#define INF 1000000000
#define BUFFER_SIZE 50000

int graph[MAX][MAX];
int dist[MAX], visited[MAX], parent[MAX];
int n, source;

char result[BUFFER_SIZE];

// Append formatted output
void add(const char *format, ...)
{
    va_list args;
    va_start(args, format);

    size_t len = strlen(result);

    if (len < sizeof(result))
        vsnprintf(result + len, sizeof(result) - len, format, args);

    va_end(args);
}

// Print current distance table
void printTable(int iteration, int selected)
{
    add("\nIteration %d", iteration);

    if (selected == -1)
        add(" (Initial Table)\n");
    else
        add(" (Selected Vertex: %c)\n", 'A' + selected);

    add("------------------------------------------------\n");
    add("Vertex :");

    for (int i = 0; i < n; i++)
        add("%8c", 'A' + i);

    add("\nDistance:");

    for (int i = 0; i < n; i++)
    {
        if (dist[i] == INF)
            add("%8s", "INF");
        else
            add("%8d", dist[i]);
    }

    add("\nVisited :");

    for (int i = 0; i < n; i++)
        add("%8d", visited[i]);

    add("\n------------------------------------------------\n");
}

// Display selected vertex list
void printVisitedList()
{
    add("\nSelected / Visited Vertex List: ");

    int found = 0;

    for (int i = 0; i < n; i++)
    {
        if (visited[i])
        {
            add("%c ", 'A' + i);
            found = 1;
        }
    }

    if (!found)
        add("None");

    add("\n");
}

// Display shortest path
void printPath(int vertex)
{
    if (vertex == source)
    {
        add("%c", 'A' + source);
        return;
    }

    if (parent[vertex] == -1)
    {
        add("No path");
        return;
    }

    printPath(parent[vertex]);
    add(" -> %c", 'A' + vertex);
}

// Dijkstra's algorithm
void dijkstra()
{
    result[0] = '\0';

    add("\n========== DIJKSTRA LINK STATE ROUTING ==========\n");

    add("Number of Vertices : %d\n", n);
    add("Source Vertex      : %c\n", 'A' + source);

    // Initialize all distances
    for (int i = 0; i < n; i++)
    {
        dist[i] = INF;
        visited[i] = 0;
        parent[i] = -1;
    }

    // Source distance is zero
    dist[source] = 0;

    add("\nSTEP 1: INITIALIZATION\n");
    add("Source distance = 0\n");
    add("All other distances = INF\n");

    printTable(0, -1);

    int iteration = 1;

    // Repeat until all reachable vertices are selected
    while (1)
    {
        int min = INF;
        int u = -1;

        // Find minimum-distance unvisited vertex
        for (int i = 0; i < n; i++)
        {
            if (!visited[i] && dist[i] < min)
            {
                min = dist[i];
                u = i;
            }
        }

        // Stop if no reachable unvisited vertex remains
        if (u == -1)
        {
            add("\nNo more reachable unvisited vertices.\n");
            break;
        }

        // Select vertex
        visited[u] = 1;

        add("\n========== ITERATION %d ==========\n", iteration);

        add("Minimum distance vertex = %c\n", 'A' + u);
        add("Minimum distance        = %d\n", dist[u]);

        add("\nCurrent selected list: ");
        for (int i = 0; i < n; i++)
        {
            if (visited[i])
                add("%c ", 'A' + i);
        }

        add("\n\nChecking neighbours of vertex %c:\n", 'A' + u);

        // Explore neighbours
        for (int v = 0; v < n; v++)
        {
            if (graph[u][v] != -1 && !visited[v])
            {
                int newDistance = dist[u] + graph[u][v];

                add("\nChecking edge %c -> %c\n",
                    'A' + u, 'A' + v);

                add("Current distance of %c = ", 'A' + v);

                if (dist[v] == INF)
                    add("INF\n");
                else
                    add("%d\n", dist[v]);

                add("New distance = %d + %d = %d\n",
                    dist[u], graph[u][v], newDistance);

                if (newDistance < dist[v])
                {
                    dist[v] = newDistance;
                    parent[v] = u;

                    add("Update: %c = %d\n",
                        'A' + v, dist[v]);
                }
                else
                {
                    add("No update: Existing distance is smaller "
                        "or equal.\n");
                }
            }
        }

        // Show updated table after each iteration
        printTable(iteration, u);
        printVisitedList();

        iteration++;
    }

    // Final shortest distances and paths
    add("\n========== FINAL SHORTEST PATHS ==========\n");

    add("%-10s %-15s %s\n",
        "Vertex", "Distance", "Shortest Path");

    for (int i = 0; i < n; i++)
    {
        add("%-10c ", 'A' + i);

        if (dist[i] == INF)
        {
            add("%-15s No path\n", "INF");
        }
        else
        {
            add("%-15d ", dist[i]);
            printPath(i);
            add("\n");
        }
    }

    add("\n===========================================\n");
}

// Receive request and parse graph
int readRequest(char *request)
{
    char *token = strtok(request, " \n\r\t");

    if (token == NULL)
        return 0;

    n = atoi(token);

    token = strtok(NULL, " \n\r\t");

    if (token == NULL)
        return 0;

    source = atoi(token);

    if (n < 1 || n > MAX || source < 0 || source >= n)
        return 0;

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            token = strtok(NULL, " \n\r\t");

            if (token == NULL)
                return 0;

            graph[i][j] = atoi(token);

            if (graph[i][j] < -1)
                return 0;

            if (i == j && graph[i][j] != 0)
                return 0;
        }
    }

    return 1;
}

int main()
{
    int serverSocket, clientSocket;

    struct sockaddr_in serverAddress, clientAddress;
    socklen_t clientLength = sizeof(clientAddress);

    char request[2000];

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(serverSocket,
             (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        exit(1);
    }

    // Listen
    if (listen(serverSocket, 5) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        exit(1);
    }

    printf("Dijkstra TCP Server waiting on port %d...\n", PORT);

    while (1)
    {
        // Accept client
        clientSocket = accept(serverSocket,
                              (struct sockaddr *)&clientAddress,
                              &clientLength);

        if (clientSocket < 0)
        {
            perror("Accept failed");
            continue;
        }

        memset(request, 0, sizeof(request));

        // Receive request until client finishes sending
        size_t received = 0;
        int bytes;

        while ((bytes = recv(clientSocket,
                             request + received,
                             sizeof(request) - received - 1, 0)) > 0)
        {
            received += bytes;

            if (received >= sizeof(request) - 1)
                break;
        }

        request[received] = '\0';

        printf("\nGraph received from client.\n");

        if (readRequest(request))
        {
            printf("Running Dijkstra's algorithm...\n");

            dijkstra();
        }
        else
        {
            strcpy(result, "Invalid graph input. Check vertices, "
                           "source and adjacency matrix.\n");
        }

        // Send result to client
        size_t total = strlen(result);
        size_t sent = 0;

        while (sent < total)
        {
            int s = send(clientSocket, result + sent,
                         total - sent, 0);

            if (s <= 0)
                break;

            sent += s;
        }

        close(clientSocket);
        printf("Result sent to client.\n");
    }

    close(serverSocket);
    return 0;
}
