#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8000
#define DATA_BITS 16
#define MAX_BITS 2048

int sendAll(int sock, const void *buffer, size_t length) {
    const char *p = (const char *)buffer;
    while (length > 0) {
        ssize_t n = send(sock, p, length, 0);
        if (n <= 0) return 0;
        p += n;
        length -= (size_t)n;
    }
    return 1;
}

void asciiToBinary(const unsigned char *message, char *bits) {
    int pos = 0;
    for (int i = 0; i < 2; i++) {
        for (int b = 7; b >= 0; b--)
            bits[pos++] = ((message[i] >> b) & 1) ? '1' : '0';
    }
    bits[pos] = '\0';
}

int isBinary(const char *s) {
    if (!s || !*s) return 0;
    for (int i = 0; s[i]; i++)
        if (s[i] != '0' && s[i] != '1') return 0;
    return 1;
}

/* Modulo-2 division: XOR the generator wherever the current leading bit is 1. */
void crcDivision(const char *input, const char *key, char *remainder) {
    int len = (int)strlen(input);
    int k = (int)strlen(key);
    char work[MAX_BITS + 1];

    strcpy(work, input);
    printf("Initial working bits: %s\n", work);
    printf("XOR steps:\n");

    for (int i = 0; i <= len - k; i++) {
        if (work[i] == '1') {
            printf("\nStep at bit %d\n", i + 1);
            printf("  Before : %s\n  XOR key: ", work);
            for (int j = 0; j < len; j++) {
                if (j >= i && j < i + k) printf("%c", key[j - i]);
                else printf(" ");
            }
            printf("\n");

            for (int j = 0; j < k; j++)
                work[i + j] = (work[i + j] == key[j]) ? '0' : '1';

            printf("  After  : %s\n", work);
        } else {
            printf("\nStep at bit %d: leading bit is 0, so no XOR; move to next bit.\n", i + 1);
        }
    }

    memcpy(remainder, work + len - (k - 1), (size_t)(k - 1));
    remainder[k - 1] = '\0';
}

int main(void) {
    int sock, errorPos;
    struct sockaddr_in server;
    char message[128], data[DATA_BITS + 1], key[MAX_BITS + 1];
    char appended[MAX_BITS + 1], remainder[MAX_BITS + 1], frame[MAX_BITS + 1];

    printf("========== CRC ASCII SENDER / CLIENT ==========\n");
    printf("Enter exactly 2 ASCII characters: ");
    if (!fgets(message, sizeof(message), stdin)) return 1;
    message[strcspn(message, "\r\n")] = '\0';

    if (strlen(message) != 2) {
        printf("Please enter exactly two characters.\n");
        return 1;
    }

    printf("\nStep 1: Convert each character into 8-bit ASCII binary.\n");
    printf("Character 1: '%c'  ASCII = %u  Binary = ", message[0], (unsigned char)message[0]);
    for (int b = 7; b >= 0; b--) printf("%d", (((unsigned char)message[0] >> b) & 1));
    printf("\n");
    printf("Character 2: '%c'  ASCII = %u  Binary = ", message[1], (unsigned char)message[1]);
    for (int b = 7; b >= 0; b--) printf("%d", (((unsigned char)message[1] >> b) & 1));
    printf("\n");

    asciiToBinary((unsigned char *)message, data);
    printf("Combined 16-bit ASCII data = %s\n", data);

    printf("\nEnter generator key (binary): ");
    if (scanf("%2048s", key) != 1 || !isBinary(key)) {
        printf("Invalid generator key. Use only 0 and 1.\n");
        return 1;
    }

    int m = (int)strlen(data);   /* always 16 */
    int k = (int)strlen(key);
    if (k < 2 || k > m || key[0] != '1' || m + k - 1 > MAX_BITS) {
        printf("Invalid key. It must start with 1 and have length from 2 to 16.\n");
        return 1;
    }

    printf("\nStep 2: Original data = %s (16 bits)\n", data);
    printf("Step 3: Generator key = %s (length = %d)\n", key, k);
    printf("Step 4: Append key length - 1 = %d zeros.\n", k - 1);

    strcpy(appended, data);
    for (int i = 0; i < k - 1; i++) appended[m + i] = '0';
    appended[m + k - 1] = '\0';
    printf("Data after appending zeros = %s\n", appended);

    printf("\nStep 5: Perform modulo-2 division using XOR.\n");
    crcDivision(appended, key, remainder);
    printf("\nCRC remainder = %s\n", remainder);

    strcpy(frame, data);
    strcat(frame, remainder);
    printf("\nStep 6: Final codeword = original 16-bit data + CRC remainder\n");
    printf("%s + %s = %s\n", data, remainder, frame);

    printf("\nEnter bit position to introduce an error (0 = no error, 1-%d): ", m + k - 1);
    if (scanf("%d", &errorPos) != 1 || errorPos < 0 || errorPos > m + k - 1) {
        printf("Invalid error position.\n");
        return 1;
    }
    if (errorPos > 0) {
        int index = errorPos - 1; /* counted from leftmost bit */
        frame[index] = (frame[index] == '0') ? '1' : '0';
        printf("Simulated error: flipped bit position %d.\n", errorPos);
    }
    printf("Codeword actually sent = %s\n", frame);

    uint32_t lengths[3];
    lengths[0] = htonl((uint32_t)strlen(data));
    lengths[1] = htonl((uint32_t)strlen(key));
    lengths[2] = htonl((uint32_t)strlen(frame));

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    if (!sendAll(sock, lengths, sizeof(lengths)) ||
        !sendAll(sock, data, strlen(data)) ||
        !sendAll(sock, key, strlen(key)) ||
        !sendAll(sock, frame, strlen(frame))) {
        perror("send");
        close(sock);
        return 1;
    }

    printf("\nSent 16-bit ASCII data, generator key and CRC codeword to server.\n");
    close(sock);
    return 0;
}
