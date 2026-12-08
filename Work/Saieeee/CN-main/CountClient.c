#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;
    char data[100];
    int count;
    int i = 0;

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr *)&server, sizeof(server));

    printf("Enter data: ");

    scanf("%s", data);

    while (data[i] != '\0')
    {
        i++;
    }

    send(sock, data, i + 1, 0);

    recv(sock, &count, sizeof(count), 0);

    printf("Byte Count = %d\n", count);

    close(sock);

    return 0;
}
