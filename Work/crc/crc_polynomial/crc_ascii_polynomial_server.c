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

int recvAll(int sock, void *buffer, size_t length) {
    char *p = (char *)buffer;
    while (length > 0) {
        ssize_t n = recv(sock, p, length, 0);
        if (n <= 0) return 0;
        p += n;
        length -= (size_t)n;
    }
    return 1;
}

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
            printf("\nStep at bit %d: leading bit is 0, no XOR; move to next bit.\n", i + 1);
        }
    }

    memcpy(remainder, work + len - (k - 1), (size_t)(k - 1));
    remainder[k - 1] = '\0';
}

int binaryString(const char *s) {
    for (int i = 0; s[i]; i++)
        if (s[i] != '0' && s[i] != '1') return 0;
    return 1;
}

void binaryToAscii(const char *bits, char *message) {
    for (int c = 0; c < 2; c++) {
        unsigned char value = 0;
        for (int b = 0; b < 8; b++)
            value = (unsigned char)((value << 1) | (bits[c * 8 + b] - '0'));
        message[c] = (char)value;
    }
    message[2] = '\0';
}

int main(void) {
    int serverSock, clientSock, opt = 1;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientLen = sizeof(clientAddr);
    uint32_t lengths[3];
    char data[DATA_BITS + 1], key[MAX_BITS + 1], frame[MAX_BITS + 1];
    char remainder[MAX_BITS + 1], recovered[3];

    serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock < 0) { perror("socket"); return 1; }
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    serverAddr.sin_port = htons(PORT);

    if (bind(serverSock, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("bind"); close(serverSock); return 1;
    }
    if (listen(serverSock, 5) < 0) {
        perror("listen"); close(serverSock); return 1;
    }

    printf("========== CRC ASCII RECEIVER / SERVER ==========\n");
    printf("CRC server listening on port %d...\n", PORT);

    clientSock = accept(serverSock, (struct sockaddr *)&clientAddr, &clientLen);
    if (clientSock < 0) { perror("accept"); close(serverSock); return 1; }

    if (!recvAll(clientSock, lengths, sizeof(lengths))) {
        printf("Could not receive lengths.\n");
        close(clientSock); close(serverSock); return 1;
    }

    uint32_t m = ntohl(lengths[0]);
    uint32_t k = ntohl(lengths[1]);
    uint32_t f = ntohl(lengths[2]);

    if (m != DATA_BITS || k < 2 || k > DATA_BITS + 1 ||
        f != m + k - 1 || f > MAX_BITS) {
        printf("Invalid message lengths.\n");
        close(clientSock); close(serverSock); return 1;
    }

    if (!recvAll(clientSock, data, m) ||
        !recvAll(clientSock, key, k) ||
        !recvAll(clientSock, frame, f)) {
        printf("Incomplete data received.\n");
        close(clientSock); close(serverSock); return 1;
    }
    data[m] = '\0'; key[k] = '\0'; frame[f] = '\0';

    if (!binaryString(data) || !binaryString(key) ||
        !binaryString(frame) || key[0] != '1' || key[k - 1] == '0') {
        printf("Invalid binary data or generator divisor.\n");
        close(clientSock); close(serverSock); return 1;
    }

    int degree = (int)k - 1;
    printf("\nStep 1: Received 16-bit ASCII data = %s\n", data);
    printf("Step 2: Received CRC divisor (coefficients) = %s\n", key);
    printf("Step 3: Divisor length = %u, polynomial degree = %d\n", k, degree);
    printf("Step 4: Received codeword = %s\n", frame);
    printf("\nStep 5: Receiver divides received codeword by the SAME divisor.\n");

    crcDivision(frame, key, remainder);
    printf("\nReceiver CRC remainder = %s\n", remainder);

    int allZero = 1;
    for (int i = 0; i < degree; i++)
        if (remainder[i] != '0') allZero = 0;

    printf("\nStep 6: Receiver decision:\n");
    if (allZero) {
        binaryToAscii(frame, recovered);
        printf("Remainder is all zeros -> NO ERROR DETECTED.\n");
        printf("Data accepted.\n");
        printf("Recovered 16-bit data = %.16s\n", frame);
        printf("Recovered ASCII characters = '%c%c'\n",
               (unsigned char)recovered[0], (unsigned char)recovered[1]);
    } else {
        printf("Non-zero remainder -> ERROR DETECTED.\n");
        printf("Data rejected; retransmission is required.\n");
        printf("CRC detects errors; it does not correct the corrupted bit.\n");
    }

    close(clientSock);
    close(serverSock);
    return 0;
}
