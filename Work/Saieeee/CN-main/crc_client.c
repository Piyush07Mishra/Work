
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

/* Send all bytes */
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

/* Receive all bytes */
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

/* Convert two ASCII characters into 16-bit binary */
void asciiToBinary(char data[], char binary[])
{
    int i, j, pos = 0;

    for (i = 0; i < 2; i++)
    {
        unsigned char ch = (unsigned char)data[i];

        for (j = 7; j >= 0; j--)
        {
            binary[pos++] = ((ch >> j) & 1) ? '1' : '0';
        }
    }

    binary[pos] = '\0';
}

/* Perform modulo-2 XOR division */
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

/* Generate CRC codeword */
void generateCRC(char data[], char key[], char codeword[])
{
    char temp[150];
    int n = strlen(data);
    int k = strlen(key);
    int i;

    strcpy(temp, data);

    for (i = 0; i < k - 1; i++)
        temp[n + i] = '0';

    temp[n + k - 1] = '\0';

    printf("\nData after appending zeros: %s\n", temp);

    xorDivision(temp, key);

    printf("CRC remainder: ");

    for (i = n; i < n + k - 1; i++)
        printf("%c", temp[i]);

    printf("\n");

    strcpy(codeword, data);

    for (i = 0; i < k - 1; i++)
        codeword[n + i] = temp[n + i];

    codeword[n + k - 1] = '\0';
}

/* Check whether a string contains only binary digits */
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

int main()
{
    int sock, i, k, code_len, bit_position;
    char data[100];
    char binary[20];
    char codeword[150];
    char status;

    struct sockaddr_in server_address = {0};
    struct CRCData packet = {0};

    printf("========== CRC CLIENT / SENDER ==========\n");

    /* Accept exactly two characters */
    printf("Enter two ASCII characters: ");

    if (fgets(data, sizeof(data), stdin) == NULL)
        return 1;

    data[strcspn(data, "\n")] = '\0';

    if (strlen(data) != 2)
    {
        printf("Please enter exactly two characters.\n");
        return 1;
    }

    /* Accept generator polynomial */
    printf("Enter generator polynomial: ");

    if (scanf("%49s", packet.key) != 1)
        return 1;

    k = strlen(packet.key);

    if (k < 2 || packet.key[0] != '1' ||
        !isBinary(packet.key))
    {
        printf("Invalid generator polynomial.\n");
        return 1;
    }

    /* ASCII conversion */
    asciiToBinary(data, binary);

    printf("\n--- ASCII CONVERSION ---\n");
    printf("Character 1: %c\n", data[0]);
    printf("Character 2: %c\n", data[1]);
    printf("16-bit ASCII data: %s\n", binary);

    /* CRC generation */
    printf("\n--- CRC GENERATION ---\n");

    generateCRC(binary, packet.key, codeword);

    code_len = strlen(codeword);

    printf("Generator: %s\n", packet.key);
    printf("Transmitted codeword: %s\n", codeword);

    /* Connect to server */
    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    server_address.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server_address,
                sizeof(server_address)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("\nTCP connection established.\n");

    /* Ask whether to simulate an error */
    printf("\n--- ERROR SIMULATION ---\n");
    printf("Enter bit position to flip (1 to %d).\n", code_len);
    printf("Enter 0 for no error: ");

    if (scanf("%d", &bit_position) != 1 ||
        bit_position < 0 || bit_position > code_len)
    {
        printf("Invalid bit position.\n");
        close(sock);
        return 1;
    }

    /* Prepare original packet */
    strcpy(packet.received, codeword);

    /* Introduce an error if requested */
    if (bit_position != 0)
    {
        int index = bit_position - 1;

        packet.received[index] =
            (packet.received[index] == '0') ? '1' : '0';

        printf("\nError introduced at bit position %d.\n",
               bit_position);

        printf("Corrupted codeword: %s\n", packet.received);
    }
    else
    {
        printf("\nNo error introduced.\n");
    }

    /* Send first transmission */
    if (send_all(sock, &packet, sizeof(packet)) < 0)
    {
        perror("Sending failed");
        close(sock);
        return 1;
    }

    printf("\nCodeword sent to receiver.\n");

    /* Receive verification status */
    if (recv_all(sock, &status, 1) < 0)
    {
        printf("Failed to receive server response.\n");
        close(sock);
        return 1;
    }

    if (status == 'N')
    {
        printf("\nReceiver: No Error Detected.\n");
        printf("Data transmitted successfully.\n");
    }
    else if (status == 'E')
    {
        printf("\nReceiver: Error Detected!\n");
        printf("Retransmitting original codeword...\n");

        /* Restore original codeword */
        strcpy(packet.received, codeword);

        if (send_all(sock, &packet, sizeof(packet)) < 0)
        {
            perror("Retransmission failed");
            close(sock);
            return 1;
        }

        printf("Original codeword retransmitted.\n");

        if (recv_all(sock, &status, 1) < 0)
        {
            printf("Failed to receive final response.\n");
            close(sock);
            return 1;
        }

        if (status == 'N')
        {
            printf("\nError recovered successfully!\n");
            printf("Retransmitted data accepted by receiver.\n");
        }
        else
        {
            printf("\nError still detected after retransmission.\n");
        }
    }
    else
    {
        printf("Invalid server response.\n");
    }

    close(sock);

    printf("\nClient terminated.\n");

    return 0;
}
