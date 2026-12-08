#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define BUFFER_SIZE 100000

int main()
{
    int clientSocket;
    struct sockaddr_in serverAddress;

    char ip[32]; /* accepts IPv4 with optional CIDR prefix */
    char request[1000];
    char buffer[BUFFER_SIZE];
    int subnetCount;
    int hosts[100];

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(clientSocket,
                (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0)
    {
        perror("Connection failed");
        close(clientSocket);
        return 1;
    }

    printf("Connected to VLSM TCP Server.\n");

    printf("Enter IP Address (e.g. 198.168.100.1 or 198.168.100.1/24): ");
    if (scanf("%15s", ip) != 1)
    {
        close(clientSocket);
        return 1;
    }

    printf("Enter number of subnets: ");
    if (scanf("%d", &subnetCount) != 1 ||
        subnetCount < 1 || subnetCount > 100)
    {
        printf("Invalid number of subnets.\n");
        close(clientSocket);
        return 1;
    }

    printf("Enter required usable hosts for each subnet:\n");

    for (int i = 0; i < subnetCount; i++)
    {
        printf("Subnet %d hosts: ", i + 1);

        if (scanf("%d", &hosts[i]) != 1 || hosts[i] <= 0)
        {
            printf("Invalid host requirement.\n");
            close(clientSocket);
            return 1;
        }
    }

    int pos = snprintf(request, sizeof(request),
                       "%s %d", ip, subnetCount);

    for (int i = 0; i < subnetCount; i++)
    {
        pos += snprintf(request + pos, sizeof(request) - pos,
                        " %d", hosts[i]);
    }

    if (send(clientSocket, request, strlen(request), 0) < 0)
    {
        perror("Send failed");
        close(clientSocket);
        return 1;
    }

    shutdown(clientSocket, SHUT_WR);

    printf("\nRequest sent successfully.\n");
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
