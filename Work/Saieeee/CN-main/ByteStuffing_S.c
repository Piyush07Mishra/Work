#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

#define FLAG 0x7E
#define ESC  0x7D

int main()
{
    int server_fd, client_fd;
    unsigned char data[100];
    unsigned char result[200];

    int n;
    int k = 0;

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8081);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));

    listen(server_fd, 5);

    printf("Byte Stuffing Server waiting...\n");

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &len);

    n = recv(client_fd, data, sizeof(data), 0);

    for (int i = 0; i < n; i++)
    {
        if (data[i] == FLAG)
        {
            result[k++] = ESC;
            result[k++] = FLAG;
        }

        else if (data[i] == ESC)
        {
            result[k++] = ESC;
            result[k++] = ESC;
        }
        else
        {
            result[k++] = data[i];
        }
    }

    send(client_fd, result, k, 0);

    printf("Byte Stuffing Completed\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
