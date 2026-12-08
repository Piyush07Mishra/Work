#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8000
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

int isBinary(const char *s) {
    if (!s || !*s) return 0;
    for (int i = 0; s[i]; i++)
        if (s[i] != '0' && s[i] != '1') return 0;
    return 1;
}

/* Print modulo-2 long division as successive XOR operations. */
void crcDivision(const char *input, const char *key, char *remainder) {
    int len = (int)strlen(input);
    int k = (int)strlen(key);
    char work[MAX_BITS + 1];

    strcpy(work, input);
    printf("Initial working bits: %s\n", work);

    printf("\nXOR steps (leading 1 means XOR with generator key):\n");
    for (int i = 0; i <= len - k; i++) {
        if (work[i] == '1') {
            printf("Step at bit %d:\n", i + 1);
            printf("  Before : ");
            for (int j = 0; j < len; j++) printf("%c", work[j]);
            printf("\n  XOR key: ");
            for (int j = 0; j < len; j++) {
                if (j >= i && j < i + k) printf("%c", key[j - i]);
                else printf(" ");
            }
            printf("\n");
            for (int j = 0; j < k; j++)
                work[i + j] = (work[i + j] == key[j]) ? '0' : '1';
            printf("  After  : ");
            for (int j = 0; j < len; j++) printf("%c", work[j]);
            printf("\n\n");
        } else {
            printf("Step at bit %d: leading bit is 0, no XOR; shift to next bit.\n", i + 1);
        }
    }

    /* The last k-1 bits are the CRC remainder. */
    memcpy(remainder, work + len - (k - 1), (size_t)(k - 1));
    remainder[k - 1] = '\0';
}

int main(void) {
    int sock;
    struct sockaddr_in server;
    char data[MAX_BITS + 1], key[MAX_BITS + 1];
    char appended[MAX_BITS + 1], remainder[MAX_BITS + 1];
    char frame[MAX_BITS + 1];

    printf("========== CRC SENDER / CLIENT ==========\n");
    printf("Enter data bits: ");
    if (scanf("%2048s", data) != 1 || !isBinary(data)) {
        printf("Invalid data. Enter binary digits only.\n");
        return 1;
    }

    printf("Enter generator key: ");
    if (scanf("%2048s", key) != 1 || !isBinary(key)) {
        printf("Invalid key. Enter binary digits only.\n");
        return 1;
    }

    int m = (int)strlen(data);
    int k = (int)strlen(key);
    if (k < 2 || k > m || m + k - 1 > MAX_BITS || key[0] != '1') {
        printf("Invalid generator. Key must start with 1, contain at least 2 bits, and be no longer than data.\n");
        return 1;
    }

    printf("\nStep 1: Original data = %s\n", data);
    printf("Step 2: Generator key = %s (length = %d)\n", key, k);
    printf("Step 3: Append n-1 zeros, where n = key length.\n");
    printf("        Number of zeros = %d\n", k - 1);

    strcpy(appended, data);
    for (int i = 0; i < k - 1; i++) appended[m + i] = '0';
    appended[m + k - 1] = '\0';
    printf("        Data after appending zeros = %s\n", appended);

    printf("\nStep 4: Perform modulo-2 division using XOR (no borrowing).\n");
    crcDivision(appended, key, remainder);
    printf("CRC remainder = %s\n", remainder);

    strcpy(frame, data);
    strcat(frame, remainder);
    printf("\nStep 5: Final transmitted codeword = original data + CRC remainder\n");
    printf("        %s + %s = %s\n", data, remainder, frame);

    /* Send two network-order lengths followed by data, key and frame. */
    uint32_t lengths[3];
    lengths[0] = htonl((uint32_t)strlen(data));
    lengths[1] = htonl((uint32_t)strlen(key));
    lengths[2] = htonl((uint32_t)strlen(frame));

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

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

    printf("\nTransmitted data, generator key and CRC codeword to server successfully.\n");
    close(sock);
    return 0;
}
