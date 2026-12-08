
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <string.h>

#define PORT 8080
#define SIZE 10000

int main()
{
    int sock;
    struct sockaddr_in serverAddr;

    char request[SIZE] = "";
    char buffer[4096];

    int n, m, source;
    int offset = 0;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("Socket");
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&serverAddr,
                sizeof(serverAddr)) < 0) {
        perror("Connection");
        close(sock);
        return 1;
    }

    printf("Enter number of vertices: ");
    scanf("%d", &n);

    printf("Enter number of directed edges: ");
    scanf("%d", &m);

    printf("Enter source vertex (0 to %d): ", n - 1);
    scanf("%d", &source);

    offset += snprintf(request + offset, SIZE - offset,
                       "%d %d %d ", n, m, source);

    printf("\nEnter edges in order (u v weight):\n");

    for (int i = 0; i < m; i++) {
        int u, v, w;

        printf("Edge %d: ", i + 1);
        scanf("%d %d %d", &u, &v, &w);

        offset += snprintf(request + offset, SIZE - offset,
                           "%d %d %d ", u, v, w);
    }

    int sent = 0;

    while (sent < offset) {
        int bytes = send(sock, request + sent,
                         offset - sent, 0);

        if (bytes <= 0) {
            perror("Send");
            close(sock);
            return 1;
        }

        sent += bytes;
    }

    shutdown(sock, SHUT_WR);

    printf("\n========== BELLMAN-FORD RESULT FROM SERVER ==========\n");

    int bytes;
    while ((bytes = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes] = '\0';
        printf("%s", buffer);
    }

    close(sock);
    return 0;
}
