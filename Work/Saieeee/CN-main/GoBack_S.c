#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int server_fd, client_fd;
    int packet, window, lost;
    int ack;

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd,
         (struct sockaddr *)&server,
         sizeof(server));

    listen(server_fd, 1);

    printf("Server waiting for connection...\n");

    client_fd = accept(server_fd,
                        (struct sockaddr *)&client,
                        &len);

    printf("Client connected.\n");

    recv(client_fd,
         &window,
         sizeof(window),
         0);

    printf("Window Size = %d\n", window);

    while (1)
    {
        recv(client_fd,
             &packet,
             sizeof(packet),
             0);

        if (packet == -1)
            break;

        recv(client_fd,
             &lost,
             sizeof(lost),
             0);

        if (lost == 1)
        {
            printf("Receiver: Packet %d LOST\n",
                   packet);

            ack = -1;

            send(client_fd,
                 &ack,
                 sizeof(ack),
                 0);

            printf("Receiver: NAK sent for Packet %d\n",
                   packet);
        }
        else
        {
            printf("Receiver: Packet %d received\n",
                   packet);

            ack = packet;

            send(client_fd,
                 &ack,
                 sizeof(ack),
                 0);

            printf("Receiver: ACK %d sent\n",
                   ack);
        }
    }

    printf("\nAll packets received.\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
