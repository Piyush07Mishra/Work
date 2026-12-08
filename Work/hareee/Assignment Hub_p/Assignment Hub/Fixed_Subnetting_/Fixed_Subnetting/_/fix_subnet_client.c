#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int sock;
    struct sockaddr_in server;

    char ip[50];
    char result[5000];

    int subnets;

    /* ==============================
       CREATE SOCKET
       ============================== */

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    /* ==============================
       SERVER DETAILS
       ============================== */

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    /* ==============================
       CONNECT
       ============================== */

    if (connect(sock,
                (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        perror("Connection failed");
        close(sock);
        exit(1);
    }

    printf("=====================================\n");
    printf("          SUBNETTING CLIENT\n");
    printf("=====================================\n");

    printf("Connected to server.\n\n");

    /* ==============================
       INPUT
       ============================== */

    printf("Enter IP address: ");
    scanf("%49s", ip);

    printf("Enter number of subnets: ");
    scanf("%d", &subnets);

    /* ==============================
       SEND IP
       ============================== */

    send(sock,
         ip,
         sizeof(ip),
         0);

    /* ==============================
       SEND SUBNET COUNT
       ============================== */

    send(sock,
         &subnets,
         sizeof(subnets),
         0);

    printf("\nData sent to server.\n");

    /* ==============================
       RECEIVE RESULT
       ============================== */

    memset(result, 0, sizeof(result));

    recv(sock,
         result,
         sizeof(result),
         0);

    /* ==============================
       DISPLAY RESULT
       ============================== */

    printf("%s\n", result);

    close(sock);

    return 0;
}