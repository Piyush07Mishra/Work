
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080

struct HammingData
{
    int total;
    int r;
    int code[30];
};

/* Receive complete structure */
int recv_all(int sock, void *buffer, int size)
{
    int received = 0;

    while (received < size)
    {
        int n = recv(sock, (char *)buffer + received,
                     size - received, 0);

        if (n <= 0)
            return -1;

        received += n;
    }

    return 0;
}

/* Convert 16-bit binary into two ASCII characters */
void binaryToASCII(int code[], int total, char output[])
{
    int i, j, pos = 0;
    unsigned char value;

    for (i = 1; i <= total; i++)
    {
        if ((i & (i - 1)) != 0)
        {
            if (pos < 16)
                output[pos++] = code[i] + '0';
        }
    }

    for (i = 0; i < 2; i++)
    {
        value = 0;

        for (j = 0; j < 8; j++)
        {
            value = (value << 1) |
                    (output[i * 8 + j] - '0');
        }

        output[i] = (char)value;
    }

    output[2] = '\0';
}

int main(void)
{
    int server_fd, client_fd;
    int i, j;
    int error_position = 0;
    int mismatch = 0;
    int code[30] = {0};

    char input[31];
    char ascii[3];

    struct HammingData packet = {0};
    struct sockaddr_in address = {0};

    printf("========== HAMMING CODE SERVER ==========\n");

    /* STEP 1: CREATE SOCKET */

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    /* STEP 2: LISTEN */

    if (listen(server_fd, 1) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        return 1;
    }

    printf("Server listening on port %d...\n", PORT);
    printf("Waiting for client...\n");

    /* STEP 3: ACCEPT CLIENT */

    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    printf("Client connected successfully.\n");

    /* STEP 4: RECEIVE DATA */

    if (recv_all(client_fd, &packet, sizeof(packet)) < 0)
    {
        printf("Failed to receive data.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    close(client_fd);

    if (packet.total != 21 || packet.r != 5)
    {
        printf("Invalid Hamming code information.\n");
        close(server_fd);
        return 1;
    }

    for (i = 1; i <= packet.total; i++)
    {
        if (packet.code[i] != 0 && packet.code[i] != 1)
        {
            printf("Invalid code received.\n");
            close(server_fd);
            return 1;
        }
    }

    printf("\n--- ORIGINAL CLIENT DATA ---\n");

    printf("Total bits = %d\n", packet.total);
    printf("Parity bits = %d\n", packet.r);

    printf("Original Hamming code (left to right): ");

    for (i = packet.total; i >= 1; i--)
        printf("%d", packet.code[i]);

    printf("\n");

    /* STEP 5: ACCEPT RECEIVED CODE */

    printf("\n--- ENTER RECEIVED HAMMING CODE ---\n");

    printf("Enter code from LEFT to RIGHT (%d bits): ",
           packet.total);

    if (scanf("%30s", input) != 1 ||
        strlen(input) != (size_t)packet.total)
    {
        printf("Invalid code length.\n");
        close(server_fd);
        return 1;
    }

    for (i = 0; i < packet.total; i++)
    {
        if (input[i] != '0' && input[i] != '1')
        {
            printf("Enter only binary digits.\n");
            close(server_fd);
            return 1;
        }

        code[packet.total - i] = input[i] - '0';
    }

    printf("\nReceived code: %s\n", input);

    /* STEP 6: COMPARE ORIGINAL AND RECEIVED */

    printf("\n--- STEP 6: COMPARE CODES ---\n");

    for (i = 1; i <= packet.total; i++)
    {
        if (code[i] != packet.code[i])
            mismatch++;
    }

    printf("Number of differing bits = %d\n", mismatch);

    if (mismatch == 0)
        printf("Received code matches original code.\n");
    else
        printf("Received code differs from original code.\n");

    /* STEP 7: PARITY CHECKING */

    printf("\n--- STEP 7: CHECK EVEN PARITY ---\n");

    for (i = 0; i < packet.r; i++)
    {
        int pos = 1 << i;
        int count = 0;

        printf("\nChecking P%d at position %d\n", pos, pos);
        printf("Positions checked: ");

        for (j = 1; j <= packet.total; j++)
        {
            if (j & pos)
            {
                printf("%d ", j);
                count += code[j];
            }
        }

        printf("\nNumber of 1s = %d\n", count);

        if (count % 2 == 0)
        {
            printf("P%d: PASS\n", pos);
        }
        else
        {
            printf("P%d: FAIL\n", pos);
            error_position += pos;
        }
    }

    /* STEP 8: ERROR DETECTION AND CORRECTION */

    printf("\n--- STEP 8: ERROR DETECTION ---\n");

    if (error_position == 0)
    {
        printf("No error detected by parity checks.\n");
    }
    else
    {
        printf("Error detected at position %d "
               "(counting from RIGHT).\n",
               error_position);

        if (error_position <= packet.total)
        {
            code[error_position] ^= 1;

            printf("Corrected bit at position %d.\n",
                   error_position);
        }
        else
        {
            printf("Syndrome is outside code length.\n");
            printf("Cannot correct this error reliably.\n");
        }
    }

    /* STEP 9: DISPLAY CORRECTED CODE */

    printf("\n--- STEP 9: FINAL HAMMING CODE ---\n");

    printf("Corrected code (left to right): ");

    for (i = packet.total; i >= 1; i--)
        printf("%d", code[i]);

    printf("\n");

    /* STEP 10: DISPLAY ASCII RESULT */

    printf("\n--- STEP 10: ASCII CONVERSION ---\n");

    binaryToASCII(code, packet.total, ascii);

    printf("Recovered ASCII characters: %c%c\n",
           ascii[0], ascii[1]);

    printf("\n--- FINAL RESULT ---\n");

    if (error_position == 0 && mismatch == 0)
    {
        printf("No error. Data received correctly.\n");
    }
    else if (error_position > 0 &&
             error_position <= packet.total)
    {
        int corrected = 1;

        for (i = 1; i <= packet.total; i++)
        {
            if (code[i] != packet.code[i])
                corrected = 0;
        }

        if (corrected)
            printf("Single-bit error corrected successfully.\n");
        else
            printf("Correction performed, but original code "
                   "was not recovered.\n");
    }
    else
    {
        printf("No reliable correction can be confirmed.\n");
    }

    close(server_fd);

    printf("\nServer terminated.\n");

    return 0;
}
