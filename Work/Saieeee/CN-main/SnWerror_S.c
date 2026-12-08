#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080

int main()
{
    int server_sock;
    int client_sock;

    struct sockaddr_in server;
    struct sockaddr_in client;

    socklen_t client_len = sizeof(client);

    int packet;
    int ack;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0)
    {
        perror("Socket error");
        return 1;
    }

    int option = 1;

    setsockopt(server_sock,
               SOL_SOCKET,
               SO_REUSEADDR,
               &option,
               sizeof(option));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_sock,
             (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("Bind error");
        return 1;
    }

    listen(server_sock, 5);

    printf("Receiver waiting...\n");

    client_sock = accept(server_sock,
                         (struct sockaddr *)&client,
                         &client_len);

    if (client_sock < 0)
    {
        perror("Accept error");
        return 1;
    }

    printf("Sender connected.\n\n");

    while (1)
    {
        int received;

        received = recv(client_sock,
                        &packet,
                        sizeof(packet),
                        MSG_WAITALL);

        if (received <= 0)
            break;

        printf("Receiver: Packet %d received\n",
               packet);

        ack = packet;

        send(client_sock,
             &ack,
             sizeof(ack),
             0);

        printf("Receiver: ACK %d sent\n",
               ack);
    }

    close(client_sock);
    close(server_sock);

    return 0;
}
