
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define MAX_SUBNETS 50
#define RESULT_SIZE 65536

/* Must match the server's Request structure */
struct Request {
    int a, b, c, d;
    int parentPrefix;
    int n;
    int hosts[MAX_SUBNETS];
};

/* Must match the server's Response structure */
struct Response {
    int status;
    char message[RESULT_SIZE];
};

/* Send all bytes, even if send() sends only part */
int send_all(int sock, const void *buffer, size_t length) {
    const char *ptr = (const char *)buffer;
    size_t total = 0;

    while (total < length) {
        ssize_t sent = send(sock, ptr + total, length - total, 0);

        if (sent <= 0)
            return -1;

        total += sent;
    }

    return 0;
}

/* Receive all bytes, even if recv() receives only part */
int recv_all(int sock, void *buffer, size_t length) {
    char *ptr = (char *)buffer;
    size_t total = 0;

    while (total < length) {
        ssize_t received = recv(sock, ptr + total,
                                length - total, 0);

        if (received <= 0)
            return -1;

        total += received;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    int clientSocket;
    struct sockaddr_in serverAddress;
    struct Request request;
    struct Response response;

    /* Default server IP is localhost */
    const char *serverIP =
        (argc > 1) ? argv[1] : "127.0.0.1";

    /* Create TCP socket */
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket < 0) {
        perror("Socket creation failed");
        return 1;
    }

    /* Configure server address */
    memset(&serverAddress, 0, sizeof(serverAddress));
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    if (inet_pton(AF_INET, serverIP,
                  &serverAddress.sin_addr) != 1) {
        printf("Invalid server IP address.\n");
        close(clientSocket);
        return 1;
    }

    /* Connect to the server */
    if (connect(clientSocket,
                (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) < 0) {
        perror("Connection failed");
        printf("Make sure the server is running on port %d.\n",
               PORT);
        close(clientSocket);
        return 1;
    }

    printf("Connected to VLSM server at %s:%d\n",
           serverIP, PORT);

    /* Read parent network details */
    printf("\nEnter parent network IP address: " );

    if (scanf("%d.%d.%d.%d",
              &request.a, &request.b,
              &request.c, &request.d) != 4) {
        printf("Invalid IP address format.\n");
        close(clientSocket);
        return 1;
    }

    if (request.a < 0 || request.a > 255 ||
        request.b < 0 || request.b > 255 ||
        request.c < 0 || request.c > 255 ||
        request.d < 0 || request.d > 255) {
        printf("IP octets must be between 0 and 255.\n");
        close(clientSocket);
        return 1;
    }

    printf("Enter parent network prefix (0-32): ");

    if (scanf("%d", &request.parentPrefix) != 1 ||
        request.parentPrefix < 0 ||
        request.parentPrefix > 32) {
        printf("Invalid prefix.\n");
        close(clientSocket);
        return 1;
    }

    printf("Enter number of subnets (1-%d): ",
           MAX_SUBNETS);

    if (scanf("%d", &request.n) != 1 ||
        request.n < 1 || request.n > MAX_SUBNETS) {
        printf("Invalid number of subnets.\n");
        close(clientSocket);
        return 1;
    }

    /* Read host requirement for each subnet */
    for (int i = 0; i < request.n; i++) {
        printf("Enter required hosts for subnet %d: ", i + 1);

        if (scanf("%d", &request.hosts[i]) != 1 ||
            request.hosts[i] <= 0) {
            printf("Host requirement must be positive.\n");
            close(clientSocket);
            return 1;
        }
    }

    /* Send the complete request to the server */
    if (send_all(clientSocket, &request,
                 sizeof(request)) < 0) {
        perror("Failed to send request");
        close(clientSocket);
        return 1;
    }

    printf("\nRequest sent to server. Waiting for results...\n");

    /* Receive the complete response from the server */
    if (recv_all(clientSocket, &response,
                 sizeof(response)) < 0) {
        perror("Failed to receive response");
        close(clientSocket);
        return 1;
    }

    /* Display the server's result */
    printf("\n========== VLSM RESULTS ==========\n");

    if (response.status == 0) {
        printf("%s\n", response.message);
    } else {
        printf("Server error:\n%s\n", response.message);
    }

    printf("==================================\n");

    close(clientSocket);

    return 0;
}

