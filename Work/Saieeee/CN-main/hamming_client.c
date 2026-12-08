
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

/* Send complete structure */
int send_all(int sock, void *buffer, int size)
{
    int sent = 0;

    while (sent < size)
    {
        int n = send(sock, (char *)buffer + sent,
                     size - sent, 0);

        if (n <= 0)
            return -1;

        sent += n;
    }

    return 0;
}

/* Convert two ASCII characters into 16 bits */
void asciiToBinary(char data[], int bits[])
{
    int i, j, pos = 0;

    for (i = 0; i < 2; i++)
    {
        unsigned char ch = (unsigned char)data[i];

        for (j = 7; j >= 0; j--)
        {
            bits[pos++] = (ch >> j) & 1;
        }
    }
}

int main(void)
{
    char data[100];
    int bits[16];
    int code[30] = {0};

    int m = 16, r = 0, total;
    int i, j;

    struct HammingData packet = {0};
    struct sockaddr_in server_address = {0};

    printf("========== HAMMING CODE CLIENT ==========\n");

    /* STEP 1: ACCEPT TWO CHARACTERS */

    printf("Enter two ASCII characters: ");

    if (fgets(data, sizeof(data), stdin) == NULL)
        return 1;

    data[strcspn(data, "\n")] = '\0';

    if (strlen(data) != 2)
    {
        printf("Please enter exactly two characters.\n");
        return 1;
    }

    /* STEP 2: ASCII TO BINARY */

    asciiToBinary(data, bits);

    printf("\n--- STEP 1: ASCII CONVERSION ---\n");

    printf("Character 1: %c\n", data[0]);
    printf("Character 2: %c\n", data[1]);

    printf("16-bit ASCII data: ");

    for (i = 0; i < m; i++)
        printf("%d", bits[i]);

    printf("\n");

    /* STEP 3: CALCULATE PARITY BITS */

    printf("\n--- STEP 2: FIND PARITY BITS ---\n");

    while ((1 << r) < (m + r + 1))
    {
        printf("2^%d = %d < %d + %d + 1 = %d\n",
               r, (1 << r), m, r, m + r + 1);

        r++;
    }

    total = m + r;

    printf("Required parity bits = %d\n", r);
    printf("Total Hamming code bits = %d\n", total);

    /* STEP 4: PLACE DATA AND PARITY BITS */

    printf("\n--- STEP 3: PLACE DATA AND PARITY BITS ---\n");

    j = 0;

    for (i = 1; i <= total; i++)
    {
        if ((i & (i - 1)) == 0)
        {
            code[i] = 0;

            printf("Position %d: Parity bit\n", i);
        }
        else
        {
            code[i] = bits[j];

            printf("Position %d: Data bit = %d\n",
                   i, bits[j]);

            j++;
        }
    }

    /* STEP 5: CALCULATE EVEN PARITY */

    printf("\n--- STEP 4: CALCULATE EVEN PARITY ---\n");

    for (i = 0; i < r; i++)
    {
        int pos = 1 << i;
        int count = 0;

        printf("\nChecking P%d at position %d\n", pos, pos);
        printf("Positions checked: ");

        for (j = 1; j <= total; j++)
        {
            if (j & pos)
            {
                printf("%d ", j);
                count += code[j];
            }
        }

        printf("\nNumber of 1s = %d\n", count);

        code[pos] = count % 2;

        printf("P%d = %d\n", pos, code[pos]);
    }

    /* STEP 6: DISPLAY FINAL HAMMING CODE */

    printf("\n--- STEP 5: FINAL HAMMING CODE ---\n");

    printf("Code positions 1 to %d: ", total);

    for (i = 1; i <= total; i++)
        printf("%d", code[i]);

    printf("\nHamming code (left to right): ");

    for (i = total; i >= 1; i--)
        printf("%d", code[i]);

    printf("\n");

    /* STEP 7: CONNECT TO SERVER */

    printf("\n--- STEP 6: TCP CONNECTION ---\n");

    int sock = socket(AF_INET, SOCK_STREAM, 0);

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

    printf("Connected to server successfully.\n");

    /* STEP 8: SEND ORIGINAL CODE */

    packet.total = total;
    packet.r = r;

    for (i = 1; i <= total; i++)
        packet.code[i] = code[i];

    if (send_all(sock, &packet, sizeof(packet)) < 0)
    {
        perror("Sending failed");
        close(sock);
        return 1;
    }

    printf("Original Hamming code sent to server.\n");

    close(sock);

    printf("TCP connection closed.\n");

    return 0;
}
