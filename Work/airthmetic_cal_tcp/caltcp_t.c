#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>

struct Data
{
    int num1;
    int num2;
    char op;
};

int main()
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddress;
    socklen_t addr_size;

    struct Data d;
    double result;

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if(serverSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Server socket created successfully\n");

    // Configure server address
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(9000);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if(bind(serverSocket, (struct sockaddr *)&serverAddress,
            sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        return 1;
    }

    printf("Socket bind successful\n");

    // Listen for clients
    if(listen(serverSocket, 5) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        return 1;
    }

    printf("Server waiting for client...\n");

    // Accept client connection
    addr_size = sizeof(serverAddress);

    clientSocket = accept(serverSocket, NULL, NULL);

    if(clientSocket < 0)
    {
        perror("Accept failed");
        close(serverSocket);
        return 1;
    }

    printf("Client connected successfully\n");

    // Receive numbers and operator
    int received = recv(clientSocket, &d, sizeof(d), MSG_WAITALL);

    if(received != sizeof(d))
    {
        printf("Failed to receive calculator data\n");
        close(clientSocket);
        close(serverSocket);
        return 1;
    }

    printf("Received: %d %c %d\n", d.num1, d.op, d.num2);

    // Perform calculation
    switch(d.op)
    {
        case '+':
            result = d.num1 + d.num2;
            break;

        case '-':
            result = d.num1 - d.num2;
            break;

        case '*':
            result = d.num1 * d.num2;
            break;

        case '/':
            if(d.num2 == 0)
            {
                printf("Error: Division by zero\n");
                result = 0;
                break;
            }

            result = (double)d.num1 / d.num2;
            break;

        default:
            printf("Invalid operator\n");
            result = 0;
    }

    printf("Result = %.2f\n", result);

    // Send result to client
    send(clientSocket, &result, sizeof(result), 0);

    close(clientSocket);
    close(serverSocket);

    return 0;
}
