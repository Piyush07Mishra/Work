
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 8192

int main()
{
    int clientSocket;
    struct sockaddr_in serverAddress;

    char ip[INET_ADDRSTRLEN];
    char request[200];
    char buffer[BUFFER_SIZE];
    int required;

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    // Configure server address
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(clientSocket,
                (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0)
    {
        perror("Connection failed");
        close(clientSocket);
        exit(1);
    }

    printf("Connected to TCP Server.\n");

    // Take inputs
    printf("Enter IP Address: ");
    scanf("%15s", ip);

    printf("Enter required number of subnets: ");
    scanf("%d", &required);

    // Prepare request
    snprintf(request, sizeof(request), "%s %d", ip, required);

    // Send request
    if (send(clientSocket, request, strlen(request), 0) < 0)
    {
        perror("Send failed");
        close(clientSocket);
        exit(1);
    }

    // Tell server that no more request data will be sent
    shutdown(clientSocket, SHUT_WR);

    printf("\nRequest sent to server successfully.\n");

    // Receive and display result
    printf("\n========== SERVER RESPONSE ==========\n");

    int n;

    while ((n = recv(clientSocket, buffer,
                     sizeof(buffer) - 1, 0)) > 0)
    {
        buffer[n] = '\0';
        printf("%s", buffer);
    }

    if (n < 0)
        perror("Receive failed");

    close(clientSocket);

    printf("\nConnection closed.\n");

    return 0;
}
