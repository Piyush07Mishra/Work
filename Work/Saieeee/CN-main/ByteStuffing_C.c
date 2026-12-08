#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;
    unsigned char data[100];
    unsigned char result[200];

    int n = 0;
    int received;

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8081);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr *)&server, sizeof(server));

    printf("Enter data: ");

    scanf("%s", data);
    
    while (data[n] != '\0')
    {
        n++;
    }

    send(sock, data, n, 0);

    received = recv(sock, result, sizeof(result), 0);

    printf("Stuffed Data: ");

    for (int i = 0; i < received; i++)
    {
        printf("%c", result[i]);
    }

    printf("\n");

    close(sock);

    return 0;
}
