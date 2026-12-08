#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int s, n;
    char ip[50], result[5000];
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

    printf("Enter number of subnets: ");
    scanf("%d", &n);

    if (send(s, ip, sizeof(ip), 0) <= 0 ||
        send(s, &n, sizeof(n), 0) <= 0)
    {
        perror("Send");
        close(s);
        return 1;
    }

    memset(result, 0, sizeof(result));

    int r = recv(s, result, sizeof(result) - 1, 0);
    if (r > 0)
    {
        result[r] = '\0';
        printf("\n%s\n", result);
    }
    else
    {
        printf("No result received.\n");
    }

    close(s);
    return 0;
}