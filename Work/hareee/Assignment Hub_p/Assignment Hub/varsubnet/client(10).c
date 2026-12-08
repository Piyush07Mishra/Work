#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_SUBNETS 20

int main()
{
    int s, n, required[MAX_SUBNETS] = {0};
    char ip[50];
    struct sockaddr_in server;

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0)
    {
        perror("Socket");
        return 1;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(s, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Connect");
        close(s);
        return 1;
    }

    printf("Enter IP address: ");
    scanf("%49s", ip);

    printf("Enter number of subnets (1-%d): ", MAX_SUBNETS);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX_SUBNETS)
    {
        printf("Invalid number of subnets.\n");
        close(s);
        return 1;
    }

    for (int i = 0; i < n; i++)
    {
        printf("Required usable hosts for subnet %d: ", i + 1);
        if (scanf("%d", &required[i]) != 1 || required[i] < 1)
        {
            printf("Invalid host requirement.\n");
            close(s);
            return 1;
        }
    }

    if (send(s, ip, sizeof(ip), 0) <= 0 ||
        send(s, &n, sizeof(n), 0) <= 0 ||
        send(s, required, sizeof(required), 0) <= 0)
    {
        perror("Send");
        close(s);
        return 1;
    }

    printf("Subnet requirements sent to server.\n");

    close(s);
    return 0;
}