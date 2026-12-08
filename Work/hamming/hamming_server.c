#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8000
#define MAX_CODE 1024

int isPowerOfTwo(int x) {
    return x > 0 && (x & (x - 1)) == 0;
}

int main(void) {
    int serverSock, clientSock;
    int opt = 1;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientLen = sizeof(clientAddr);
    char message[MAX_CODE + 4];
    int received = 0;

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

    printf("Hamming Code Server listening on port %d...\n", PORT);
    clientSock = accept(serverSock, (struct sockaddr *)&clientAddr, &clientLen);
    if (clientSock < 0) {
        perror("accept");
        close(serverSock);
        return 1;
    }

    /* Read until the terminating null byte. */
    while (received < MAX_CODE + 3) {
        char ch;
        ssize_t bytes = recv(clientSock, &ch, 1, 0);
        if (bytes <= 0) break;
        if (ch == '\0') break;
        message[received++] = ch;
    }
    message[received] = '\0';

    if (received < 4) {
        printf("Invalid/incomplete message received.\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    int n = (message[0] - '0') * 100 +
            (message[1] - '0') * 10 +
            (message[2] - '0');

    if (n <= 0 || n >= MAX_CODE || received != n + 3) {
        printf("Invalid codeword length.\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    int code[MAX_CODE] = {0};
    for (int i = 0; i < n; i++) {
        char bit = message[3 + i];
        if (bit != '0' && bit != '1') {
            printf("Invalid non-binary bit received.\n");
            close(clientSock);
            close(serverSock);
            return 1;
        }
        code[n - i] = bit - '0'; /* wire string is positions n down to 1 */
    }

    printf("\n========== HAMMING ERROR DETECTION & CORRECTION ==========\n");
    printf("Received codeword (positions n to 1): ");
    for (int pos = n; pos >= 1; pos--) printf("%d", code[pos]);
    printf("\n\nStep 1: Display received bits with their positions:\n");
    for (int pos = n; pos >= 1; pos--)
        printf("Position %2d = %d%s\n", pos, code[pos],
               isPowerOfTwo(pos) ? " (parity bit)" : " (data bit)");

    printf("\nStep 2: Recalculate even parity checks and form syndrome.\n");
    int syndrome = 0;
    int bitIndex = 0;
    for (int p = 1; p <= n; p *= 2) {
        int count = 0;
        printf("P%d checks positions: ", p);
        for (int pos = 1; pos <= n; pos++) {
            if ((pos & p) != 0) {
                printf("%d ", pos);
                count += code[pos];
            }
        }
        int check = count % 2;
        printf("\nNumber of 1s = %d (%s), parity result = %d\n",
               count, (count % 2) ? "odd" : "even", check);
        if (check != 0) {
            syndrome += p;
            bitIndex |= p;
        }
        printf("P%d check bit = %d\n\n", p, check);
        if (p > n / 2) break;
    }

    printf("Syndrome bits (highest parity bit to P1) = ");
    /* Print syndrome in the parity-bit order, highest to lowest. */
    int highest = 1;
    while (highest <= n / 2) highest *= 2;
    for (int p = highest; p >= 1; p /= 2) {
        if (p <= n) printf("%d", (syndrome & p) ? 1 : 0);
        if (p == 1) break;
    }
    printf("\nDecimal syndrome = %d\n", syndrome);

    if (syndrome == 0) {
        printf("No error detected. Received codeword is valid.\n");
    } else if (syndrome <= n) {
        printf("Error detected at bit position %d.\n", syndrome);
        printf("Correcting by flipping bit %d: %d -> %d\n",
               syndrome, code[syndrome], code[syndrome] ^ 1);
        code[syndrome] ^= 1;
        printf("Corrected codeword (positions n to 1): ");
        for (int pos = n; pos >= 1; pos--) printf("%d", code[pos]);
        printf("\n");
    } else {
        printf("Syndrome is outside the codeword; cannot correct reliably.\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    printf("\nStep 3: Extract original data bits (skip parity positions 1,2,4,8,...):\n");
    printf("Extracted data = ");
    for (int pos = n; pos >= 1; pos--) {
        if (!isPowerOfTwo(pos)) printf("%d", code[pos]);
    }
    printf("\n");

    close(clientSock);
    close(serverSock);
    return 0;
}
