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
    socklen_t addr_size = sizeof(serverAddress);

    struct Data d;
    double result;

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if(clientSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Client socket created successfully\n");

    // Server address
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(9000);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Input numbers and operator
    printf("Enter First Number: ");
    scanf("%d", &d.num1);

    printf("Enter Operator (+, -, *, /): ");
    scanf(" %c", &d.op);

    printf("Enter Second Number: ");
    scanf("%d", &d.num2);

    // Send request to server
    sendto(clientSocket, &d, sizeof(d), 0,
           (struct sockaddr *)&serverAddress, addr_size);

    // Receive result
    recvfrom(clientSocket, &result, sizeof(result), 0,
             NULL, NULL);

    printf("\nResult from Server = %.2f\n", result);

    close(clientSocket);

    return 0;
}
