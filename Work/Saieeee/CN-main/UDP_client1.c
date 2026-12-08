#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main()
{
    int client_socket;

    char client_message[] = "Hello Server";
    char server_reply[256];

    struct sockaddr_in server_addr;
    socklen_t addr_size = sizeof(server_addr);

    // Create UDP socket
    client_socket = socket(AF_INET, SOCK_DGRAM, 0);

    if(client_socket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

    // Server details
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9000);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Send message to server
    sendto(client_socket, client_message, sizeof(client_message), 0,
           (struct sockaddr *)&server_addr, addr_size);

    printf("Message sent to server\n");

    // Receive reply
    recvfrom(client_socket, server_reply, sizeof(server_reply), 0,
             (struct sockaddr *)&server_addr, &addr_size);

    printf("Reply from server: %s\n", server_reply);

    close(client_socket);

    return 0;
}
