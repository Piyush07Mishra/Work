#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8081
#define MAXV 10
#define INPUT_SIZE 2048
#define OUTPUT_SIZE 24000

int main(void)
{
    int sockfd;
    struct sockaddr_in server;
    socklen_t server_len = sizeof(server);

    int n, source;
    int graph[MAXV][MAXV];

    char input[INPUT_SIZE];
    char output[OUTPUT_SIZE];

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("====================================\n");
    printf("       DIJKSTRA UDP CLIENT\n");
    printf("====================================\n");

    printf("Enter number of vertices (maximum %d): ", MAXV);

    if (scanf("%d", &n) != 1 || n < 1 || n > MAXV)
    {
        printf("Invalid vertex count.\n");
        close(sockfd);
        return 1;
    }

    printf("\nVertices are named A, B, C, D, ...\n");
    printf("Enter the cost matrix.\n");
    printf("Use 999 for no direct connection.\n\n");

    for (int i = 0; i < n; i++)
    {
        printf("Row %c: ", 'A' + i);

        for (int j = 0; j < n; j++)
        {
            if (scanf("%d", &graph[i][j]) != 1 ||
                graph[i][j] < 0)
            {
                printf("Invalid matrix entry.\n");
                close(sockfd);
                return 1;
            }
        }
    }

    printf("\nEnter source vertex number (A=0, B=1, ...): ");

    if (scanf("%d", &source) != 1 ||
        source < 0 || source >= n)
    {
        printf("Invalid source vertex.\n");
        close(sockfd);
        return 1;
    }

    int used = snprintf(input, sizeof(input), "%d ", n);

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            int written = snprintf(
                input + used, sizeof(input) - (size_t)used,
                "%d ", graph[i][j]);

            if (written < 0 ||
                (size_t)written >= sizeof(input) - (size_t)used)
            {
                printf("Input is too large.\n");
                close(sockfd);
                return 1;
            }

            used += written;
        }
    }

    int written = snprintf(
        input + used, sizeof(input) - (size_t)used,
        "%d", source);

    if (written < 0 ||
        (size_t)written >= sizeof(input) - (size_t)used)
    {
        printf("Input is too large.\n");
        close(sockfd);
        return 1;
    }

    if (sendto(sockfd, input, strlen(input) + 1, 0,
               (struct sockaddr *)&server, server_len) < 0)
    {
        perror("sendto failed");
        close(sockfd);
        return 1;
    }

    printf("\nWaiting for the Dijkstra simulation...\n");

    ssize_t received = recvfrom(
        sockfd, output, sizeof(output) - 1, 0,
        (struct sockaddr *)&server, &server_len);

    if (received < 0)
    {
        perror("recvfrom failed");
        close(sockfd);
        return 1;
    }

    output[received] = '\0';

    printf("\n%s\n", output);

    close(sockfd);
    return 0;
}
