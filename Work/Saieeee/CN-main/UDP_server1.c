#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main()
{
    int server_socket;
    char server_message[] = "Hello";
    char client_message[256];

    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // Create UDP socket
    server_socket = socket(AF_INET, SOCK_DGRAM, 0);

    if(server_socket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

    // Server Address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9000);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if(bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        printf("Binding failed\n");
        return 1;
    }

    printf("Binding successful\n");
    printf("Waiting for client...\n");

    // Receive message from client
    recvfrom(server_socket, client_message, sizeof(client_message), 0,
             (struct sockaddr *)&client_addr, &client_len);

    printf("Message from client: %s\n", client_message);

    // Send reply
    sendto(server_socket, server_message, sizeof(server_message), 0,
           (struct sockaddr *)&client_addr, client_len);

    printf("Reply sent to client\n");

    close(server_socket);

    return 0;
}
