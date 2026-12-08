#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8080
#define MAXV 20
#define MAXE 200
#define BUFFER_SIZE 10000
#define RESULT_SIZE 30000

int main(void)
{
    int sockfd;
    struct sockaddr_in server;

    char buffer[BUFFER_SIZE];
    char result[RESULT_SIZE];

    int n, m, source;
    int i;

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

    /* Input number of vertices */
    printf("Enter number of vertices: ");
    if (scanf("%d", &n) != 1 || n < 1 || n > MAXV)
    {
        printf("Invalid number of vertices. Use 1 to %d.\n", MAXV);
        close(sockfd);
        return 1;
    }

    /* Input number of edges */
    printf("Enter number of edges: ");
    if (scanf("%d", &m) != 1 || m < 0 || m > MAXE)
    {
        printf("Invalid number of edges. Use 0 to %d.\n", MAXE);
        close(sockfd);
        return 1;
    }

    /*
     * Prepare request:
     * First line: number of vertices and edges
     */
    int length = snprintf(buffer, sizeof(buffer), "%d %d ", n, m);

    if (length < 0 || (size_t)length >= sizeof(buffer))
    {
        printf("Input is too large.\n");
        close(sockfd);
        return 1;
    }

    /* Input edge list */
    printf("\nEnter each edge as:\n");
    printf("Source Destination Cost\n");
    printf("Use vertex numbers from 0 to %d.\n", n - 1);
    printf("Negative edge costs are allowed.\n\n");

    for (i = 0; i < m; i++)
    {
        int u, v, weight;

        printf("Edge %d: ", i + 1);

        if (scanf("%d %d %d", &u, &v, &weight) != 3)
        {
            printf("Invalid edge input.\n");
            close(sockfd);
            return 1;
        }

        if (u < 0 || u >= n || v < 0 || v >= n)
        {
            printf("Invalid vertices. Use 0 to %d.\n", n - 1);
            close(sockfd);
            return 1;
        }

        int written = snprintf(
            buffer + length,
            sizeof(buffer) - (size_t)length,
            "%d %d %d ",
            u, v, weight
        );

        if (written < 0 ||
            (size_t)written >= sizeof(buffer) - (size_t)length)
        {
            printf("Input is too large to send.\n");
            close(sockfd);
            return 1;
        }

        length += written;
    }

    /* Input source vertex */
    printf("\nEnter source vertex: ");

    if (scanf("%d", &source) != 1 ||
        source < 0 || source >= n)
    {
        printf("Invalid source vertex. Use 0 to %d.\n", n - 1);
        close(sockfd);
        return 1;
    }

    /* Append source vertex to request */
    int written = snprintf(
        buffer + length,
        sizeof(buffer) - (size_t)length,
        "%d",
        source
    );

    if (written < 0 ||
        (size_t)written >= sizeof(buffer) - (size_t)length)
    {
        printf("Input is too large to send.\n");
        close(sockfd);
        return 1;
    }

    length += written;

    /* Send graph to server */
    if (sendto(sockfd,
               buffer,
               (size_t)length + 1,
               0,
               (struct sockaddr *)&server,
               sizeof(server)) < 0)
    {
        perror("sendto failed");
        close(sockfd);
        return 1;
    }

    printf("\nGraph sent to server.\n");
    printf("Waiting for Bellman-Ford result...\n");

    /* Receive result */
    ssize_t received = recvfrom(
        sockfd,
        result,
        sizeof(result) - 1,
        0,
        NULL,
        NULL
    );

    if (received < 0)
    {
        perror("recvfrom failed");
        close(sockfd);
        return 1;
    }

    result[received] = '\0';

    /* Display result */
    printf("\n\n%s\n", result);

    /* Close socket */
    close(sockfd);

    return 0;
}
