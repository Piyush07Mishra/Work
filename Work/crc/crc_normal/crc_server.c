#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8000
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

    memcpy(remainder, work + len - (k - 1), (size_t)(k - 1));
    remainder[k - 1] = '\0';
}

int main(void) {
    int serverSock, clientSock, opt = 1;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientLen = sizeof(clientAddr);
    uint32_t lengths[3];
    char data[MAX_BITS + 1], key[MAX_BITS + 1], frame[MAX_BITS + 1];
    char remainder[MAX_BITS + 1];

    serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock < 0) {
        perror("socket");
        return 1;
    }

    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    serverAddr.sin_port = htons(PORT);

    if (bind(serverSock, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("bind");
        close(serverSock);
        return 1;
    }
    if (listen(serverSock, 5) < 0) {
        perror("listen");
        close(serverSock);
        return 1;
    }

    printf("========== CRC RECEIVER / SERVER ==========\n");
    printf("CRC server listening on port %d...\n", PORT);

    clientSock = accept(serverSock, (struct sockaddr *)&clientAddr, &clientLen);
    if (clientSock < 0) {
        perror("accept");
        close(serverSock);
        return 1;
    }

    if (!recvAll(clientSock, lengths, sizeof(lengths))) {
        printf("Could not receive message lengths.\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    uint32_t m = ntohl(lengths[0]);
    uint32_t k = ntohl(lengths[1]);
    uint32_t f = ntohl(lengths[2]);

    if (m == 0 || k < 2 || k > m || f != m + k - 1 ||
        m > MAX_BITS || k > MAX_BITS || f > MAX_BITS) {
        printf("Invalid message lengths.\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    if (!recvAll(clientSock, data, m) ||
        !recvAll(clientSock, key, k) ||
        !recvAll(clientSock, frame, f)) {
        printf("Incomplete data received.\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }
    data[m] = '\0';
    key[k] = '\0';
    frame[f] = '\0';

    for (uint32_t i = 0; i < m; i++)
        if (data[i] != '0' && data[i] != '1') {
            printf("Invalid data bits.\n");
            close(clientSock); close(serverSock); return 1;
        }
    for (uint32_t i = 0; i < k; i++)
        if (key[i] != '0' && key[i] != '1') {
            printf("Invalid generator key.\n");
            close(clientSock); close(serverSock); return 1;
        }
    for (uint32_t i = 0; i < f; i++)
        if (frame[i] != '0' && frame[i] != '1') {
            printf("Invalid received codeword.\n");
            close(clientSock); close(serverSock); return 1;
        }
    if (key[0] != '1') {
        printf("Invalid generator key: it must start with 1.\n");
        close(clientSock); close(serverSock); return 1;
    }

    printf("\nStep 1: Received original data = %s\n", data);
    printf("Step 2: Received generator key = %s\n", key);
    printf("Step 3: Received transmitted codeword = %s\n", frame);

    printf("\nStep 4: Receiver divides the received codeword by the SAME key.\n");
    crcDivision(frame, key, remainder);
    printf("Receiver CRC remainder = %s\n", remainder);

    int allZero = 1;
    for (uint32_t i = 0; i < k - 1; i++)
        if (remainder[i] != '0') allZero = 0;

    printf("\nStep 5: Receiver decision:\n");
    if (allZero) {
        printf("Remainder is all zeros -> NO ERROR DETECTED.\n");
        printf("Data accepted: %s\n", data);
    } else {
        printf("Remainder is non-zero -> ERROR DETECTED.\n");
        printf("Received data is rejected; retransmission is required.\n");
    }

    close(clientSock);
    close(serverSock);
    return 0;
}
