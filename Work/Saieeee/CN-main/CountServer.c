#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int server_fd, client_fd;
    char data[100];
    int count = 0;
    int i;

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));

    listen(server_fd, 5);

    printf("Server waiting...\n");

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &len);

    recv(client_fd, data, sizeof(data), 0);

    while (data[count] != '\0')
    {
        count++;
    }

    printf("Received Data: %s\n", data);
    printf("Byte Count: %d\n", count);

    send(client_fd, &count, sizeof(count), 0);

    close(client_fd);
    close(server_fd);

    return 0;
}
