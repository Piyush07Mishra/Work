
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define MAX 10
#define BUFFER_SIZE 4096

int main()
{
    int clientSocket;
    struct sockaddr_in serverAddress;

    int n, source;
    int graph[MAX][MAX];

    char request[2000];
    char buffer[BUFFER_SIZE];

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    // Configure server address
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket,
                (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0)
    {
        perror("Connection failed");
        close(clientSocket);
        exit(1);
    }

    printf("Connected to Dijkstra TCP Server.\n");

    // Input number of vertices
    printf("\nEnter number of vertices (maximum %d): ", MAX);
    scanf("%d", &n);

    if (n < 1 || n > MAX)
    {
        printf("Invalid number of vertices.\n");
        close(clientSocket);
        return 1;
    }

    // Input source vertex
    printf("Enter source vertex (0 to %d): ", n - 1);
    scanf("%d", &source);

    if (source < 0 || source >= n)
    {
        printf("Invalid source vertex.\n");
        close(clientSocket);
        return 1;
    }

    // Input adjacency matrix
    printf("\nEnter adjacency matrix:\n");
    printf("Enter -1 where there is no edge.\n");
    printf("Enter 0 on the diagonal.\n\n");

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            printf("Weight from %c to %c: ",
                   'A' + i, 'A' + j);

            scanf("%d", &graph[i][j]);

            if (graph[i][j] < -1 ||
                (i == j && graph[i][j] != 0))
            {
                printf("Invalid weight. Use non-negative "
                       "weights or -1 for no edge.\n");
                close(clientSocket);
                return 1;
            }
        }
    }

    // Prepare request
    int offset = snprintf(request, sizeof(request),
                          "%d %d ", n, source);

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            offset += snprintf(request + offset,
                               sizeof(request) - offset,
                               "%d ", graph[i][j]);
        }
    }

    // Send graph to server
    size_t total = strlen(request);
    size_t sent = 0;

    while (sent < total)
    {
        int s = send(clientSocket, request + sent,
                     total - sent, 0);

        if (s <= 0)
        {
            perror("Send failed");
            close(clientSocket);
            return 1;
        }

        sent += s;
    }

    // Finish sending request
    shutdown(clientSocket, SHUT_WR);

    printf("\nGraph sent to server successfully.\n");

    // Receive result
    printf("\n========== DIJKSTRA SERVER OUTPUT ==========\n");

    int bytes;

    while ((bytes = recv(clientSocket, buffer,
                         sizeof(buffer) - 1, 0)) > 0)
    {
        buffer[bytes] = '\0';
        printf("%s", buffer);
    }

    if (bytes < 0)
        perror("Receive failed");

    close(clientSocket);

    printf("\nConnection closed.\n");

    return 0;
}
