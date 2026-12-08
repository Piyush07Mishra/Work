#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;

    char data[200];
    char result[400];

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8082);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr *)&server, sizeof(server));

    printf("Enter binary data: ");
    scanf("%s", data);

    send(sock, data, strlen(data) + 1, 0);
    recv(sock, result, sizeof(result), 0);

    printf("Stuffed Data: %s\n", result);

    close(sock);

    return 0;
}
