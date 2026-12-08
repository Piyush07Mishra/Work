
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080

struct CRCData
{
    char key[50];
    char received[150];
};

/* Receive complete data */
int recv_all(int sock, void *buffer, size_t size)
{
    size_t received = 0;

    while (received < size)
    {
        ssize_t count = recv(sock,
                             (char *)buffer + received,
                             size - received, 0);

        if (count <= 0)
            return -1;

        received += count;
    }

    return 0;
}

/* Send complete data */
int send_all(int sock, const void *buffer, size_t size)
{
    size_t sent = 0;

    while (sent < size)
    {
        ssize_t count = send(sock,
                             (const char *)buffer + sent,
                             size - sent, 0);

        if (count <= 0)
            return -1;

        sent += count;
    }

    return 0;
}

/* XOR division */
void xorDivision(char bits[], const char key[])
{
    int len = strlen(bits);
    int k = strlen(key);
    int i, j;

    for (i = 0; i <= len - k; i++)
    {
        if (bits[i] == '1')
        {
            for (j = 0; j < k; j++)
            {
                bits[i + j] =
                    (bits[i + j] == key[j]) ? '0' : '1';
            }
        }
    }
}

/* Validate binary string */
int isBinary(char str[])
{
    int i;

    for (i = 0; str[i] != '\0'; i++)
    {
        if (str[i] != '0' && str[i] != '1')
            return 0;
    }

    return 1;
}

/* Check CRC remainder */
int checkCRC(char received[], char key[])
{
    char temp[150];
    int len = strlen(received);
    int i;
    int error = 0;

    strcpy(temp, received);

    printf("\nReceived codeword: %s\n", received);

    printf("\n--- XOR DIVISION AT RECEIVER ---\n");

    xorDivision(temp, key);

    printf("CRC remainder: ");

    for (i = len - strlen(key) + 1; i < len; i++)
    {
        printf("%c", temp[i]);

        if (temp[i] == '1')
            error = 1;
    }

    printf("\n");

    return error;
}

/* Convert 16-bit binary data into two ASCII characters */
void binaryToASCII(char binary[], char output[])
{
    int i, j;
    unsigned char value;

    for (i = 0; i < 2; i++)
    {
        value = 0;

        for (j = 0; j < 8; j++)
        {
            value = (value << 1) |
                    (binary[i * 8 + j] - '0');
        }

        output[i] = (char)value;
    }

    output[2] = '\0';
}

int main()
{
    int server_fd, client_socket;
    int opt = 1;
    int k, len, i;
    int error;

    char status;
    char decoded[3];

    struct sockaddr_in address = {0};
    socklen_t addrlen = sizeof(address);

    struct CRCData packet = {0};

    printf("========== CRC SERVER / RECEIVER ==========\n");

    /* Create socket */
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    /* Bind */
    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    /* Listen */
    if (listen(server_fd, 1) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        return 1;
    }

    printf("Server waiting for client...\n");

    /* Accept connection */
    client_socket = accept(server_fd,
                           (struct sockaddr *)&address,
                           &addrlen);

    if (client_socket < 0)
    {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    printf("\nTCP connection established.\n");

    /* Receive first transmission */
    if (recv_all(client_socket, &packet, sizeof(packet)) < 0)
    {
        printf("Failed to receive data.\n");
        close(client_socket);
        close(server_fd);
        return 1;
    }

    /* Validate received packet */
    if (memchr(packet.key, '\0', sizeof(packet.key)) == NULL ||
        memchr(packet.received, '\0',
               sizeof(packet.received)) == NULL)
    {
        printf("Invalid packet received.\n");
        close(client_socket);
        close(server_fd);
        return 1;
    }

    k = strlen(packet.key);
    len = strlen(packet.received);

    if (k < 2 || packet.key[0] != '1' ||
        len != 16 + k - 1 ||
        !isBinary(packet.key) ||
        !isBinary(packet.received))
    {
        printf("Invalid generator or received codeword.\n");
        close(client_socket);
        close(server_fd);
        return 1;
    }

    printf("\nGenerator polynomial: %s\n", packet.key);

    printf("\n========== FIRST TRANSMISSION ==========\n");

    error = checkCRC(packet.received, packet.key);

    if (error == 0)
    {
        printf("\nNo Error Detected!\n");

        status = 'N';

        if (send_all(client_socket, &status, 1) < 0)
        {
            perror("Response failed");
            close(client_socket);
            close(server_fd);
            return 1;
        }

        /* Decode the original 16-bit ASCII data */
        packet.received[16] = '\0';
        binaryToASCII(packet.received, decoded);

        printf("\nReceived ASCII data: %s\n", decoded);
    }
    else
    {
        printf("\nError Detected!\n");
        printf("Requesting retransmission from client.\n");

        status = 'E';

        if (send_all(client_socket, &status, 1) < 0)
        {
            perror("Response failed");
            close(client_socket);
            close(server_fd);
            return 1;
        }

        /* Receive retransmitted packet */
        if (recv_all(client_socket, &packet, sizeof(packet)) < 0)
        {
            printf("Retransmission failed.\n");
            close(client_socket);
            close(server_fd);
            return 1;
        }

        /* Validate retransmitted packet */
        if (memchr(packet.key, '\0', sizeof(packet.key)) == NULL ||
            memchr(packet.received, '\0',
                   sizeof(packet.received)) == NULL ||
            strcmp(packet.key, packet.key) != 0)
        {
            printf("Invalid retransmitted packet.\n");
            close(client_socket);
            close(server_fd);
            return 1;
        }

        k = strlen(packet.key);
        len = strlen(packet.received);

        if (k < 2 || packet.key[0] != '1' ||
            len != 16 + k - 1 ||
            !isBinary(packet.key) ||
            !isBinary(packet.received))
        {
            printf("Invalid retransmitted codeword.\n");
            close(client_socket);
            close(server_fd);
            return 1;
        }

        printf("\n========== RETRANSMISSION ==========\n");

        error = checkCRC(packet.received, packet.key);

        if (error == 0)
        {
            printf("\nNo Error Detected After Retransmission!\n");

            status = 'N';

            packet.received[16] = '\0';
            binaryToASCII(packet.received, decoded);

            printf("\nRecovered ASCII data: %s\n", decoded);
        }
        else
        {
            printf("\nError still detected!\n");

            status = 'E';
        }

        if (send_all(client_socket, &status, 1) < 0)
            perror("Final response failed");
    }

    printf("\nServer terminated.\n");

    close(client_socket);
    close(server_fd);

    return 0;
}
