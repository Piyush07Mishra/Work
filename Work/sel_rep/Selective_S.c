#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int server_fd, client_fd;
    int packet, lost, ack;

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd,
         (struct sockaddr *)&server,
         sizeof(server));

    listen(server_fd, 1);

    printf("Server waiting...\n");

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &len);

    printf("Client connected.\n");

    while(1)
    {
        recv(client_fd,
             &packet,
             sizeof(packet),
             0);

        if(packet == -1)
            break;

        recv(client_fd,
             &lost,
             sizeof(lost),
             0);

        if(lost == 1)
        {
            printf("\nPacket %d lost",
                   packet);

            ack = -1;
        }
        else
        {
            printf("\nPacket %d received",
                   packet);

            ack = packet;
        }

        send(client_fd,
             &ack,
             sizeof(ack),
             0);
    }

    printf("\n\nAll packets received.\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
