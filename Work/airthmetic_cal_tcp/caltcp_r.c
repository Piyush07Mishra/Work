#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

struct Data
{
    int num1;
    int num2;
    char op;
};

int main()
{
    int clientSocket;
    struct sockaddr_in serverAddress;

    struct Data d;
    double result;

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if(clientSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Client socket created successfully\n");

    // Configure server address
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(9000);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if(connect(clientSocket, (struct sockaddr *)&serverAddress,
               sizeof(serverAddress)) < 0)
    {
        perror("Connection failed");
        close(clientSocket);
        return 1;
    }

    printf("Connected to server successfully\n");

    // Input numbers and operator
    printf("Enter First Number: ");
    scanf("%d", &d.num1);

    printf("Enter Operator (+, -, *, /): ");
    scanf(" %c", &d.op);

    printf("Enter Second Number: ");
    scanf("%d", &d.num2);

    // Send data to server
    if(send(clientSocket, &d, sizeof(d), 0) != sizeof(d))
    {
        printf("Failed to send data\n");
        close(clientSocket);
        return 1;
    }

    // Receive result
    int received = recv(clientSocket, &result, sizeof(result), MSG_WAITALL);

    if(received != sizeof(result))
    {
        printf("Failed to receive result\n");
        close(clientSocket);
        return 1;
    }

    printf("\nResult from Server = %.2f\n", result);

    close(clientSocket);

    return 0;
}
