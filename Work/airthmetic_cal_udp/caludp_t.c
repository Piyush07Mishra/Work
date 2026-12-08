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
    int serverSocket;
    struct sockaddr_in serverAddress, clientAddress;
    socklen_t addr_size = sizeof(clientAddress);

    struct Data d;
    double result;

    // Create UDP socket
    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if(serverSocket < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Server socket created successfully\n");

    // Server address
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(9000);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if(bind(serverSocket,
            (struct sockaddr *)&serverAddress,
            sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        return 1;
    }

    printf("Server waiting for client...\n");

    // Receive numbers and operator
    recvfrom(serverSocket, &d, sizeof(d), 0,
             (struct sockaddr *)&clientAddress, &addr_size);

    printf("\nReceived from client: %d %c %d\n",
           d.num1, d.op, d.num2);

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
    sendto(serverSocket, &result, sizeof(result), 0,
           (struct sockaddr *)&clientAddress, addr_size);

    close(serverSocket);

    return 0;
}
