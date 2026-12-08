#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main() {

    int sock;
    struct sockaddr_in server;

    char ip[50];
    int subnets;
    int required[20];

    /* Create socket */

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {

        perror("Socket creation failed");
        return 1;
    }

    /* Server details */

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    /* Connect */

    if (connect(sock,
                (struct sockaddr *)&server,
                sizeof(server)) < 0) {

        perror("Connection failed");
        close(sock);
        return 1;
    }

    /* Input IP */

    printf("Enter IP address: ");
    scanf("%49s", ip);

    /* Input number of subnets */

    printf("Enter number of subnets: ");
    scanf("%d", &subnets);

    /* Input requirements */

    printf("\nEnter required number of IP addresses for each subnet:\n");

    for (int i = 0; i < subnets; i++) {

        printf("Subnet %d: ", i + 1);
        scanf("%d", &required[i]);
    }

    /* Send IP */

    send(sock,
         ip,
         sizeof(ip),
         0);

    /* Send number of subnets */

    send(sock,
         &subnets,
         sizeof(subnets),
         0);

    /* Send requirements */

    send(sock,
         required,
         sizeof(required),
         0);

    close(sock);

    return 0;
}