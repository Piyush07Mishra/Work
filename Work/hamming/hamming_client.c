#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8000
#define MAX_DATA 900
#define MAX_CODE 1024

int isPowerOfTwo(int x) {
    return x > 0 && (x & (x - 1)) == 0;
}

int main(void) {
    int sock;
    struct sockaddr_in server;
    char data[MAX_DATA + 1];
    int code[MAX_CODE] = {0};
    char message[MAX_CODE];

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

    printf("Enter binary data: ");
    if (scanf("%900s", data) != 1) {
        printf("Invalid input.\n");
        close(sock);
        return 1;
    }

    int m = (int)strlen(data);
    for (int i = 0; i < m; i++) {
        if (data[i] != '0' && data[i] != '1') {
            printf("Enter binary digits only.\n");
            close(sock);
            return 1;
        }
    }

    /* Find r such that 2^r >= m + r + 1. */
    int r = 0;
    while ((1 << r) < m + r + 1) r++;
    int n = m + r;

    printf("\n========== HAMMING CODE GENERATION (EVEN PARITY) ==========\n");
    printf("Number of data bits (m) = %d\n", m);
    printf("Find parity bits r: 2^r >= m + r + 1\n");
    printf("Required parity bits (r) = %d\n", r);
    printf("Total codeword bits (n) = m + r = %d\n", n);

    printf("\nStep 1: Place parity bits at positions 1, 2, 4, 8, ...\n");
    printf("Place data bits in all remaining positions (from left to right):\n");
    int j = 0;
    for (int pos = 1; pos <= n; pos++) {
        if (isPowerOfTwo(pos)) {
            code[pos] = 0; /* parity bit calculated later */
            printf("Position %2d: P%-2d (reserved)\n", pos, pos);
        } else {
            code[pos] = data[m - 1 - j] - '0';
            printf("Position %2d: data bit %c\n", pos, data[m - 1 - j]);
            j++;
        }
    }

    printf("\nStep 2: Calculate each even-parity bit.\n");
    for (int k = 0; k < r; k++) {
        int p = 1 << k;
        int count = 0;
        printf("P%d checks positions: ", p);
        for (int pos = 1; pos <= n; pos++) {
            if ((pos & p) != 0 && pos != p) {
                printf("%d ", pos);
                count += code[pos];
            }
        }
        code[p] = count % 2; /* make total number of 1s even */
        printf("\nNumber of 1s excluding P%d = %d (%s)\n",
               p, count, (count % 2) ? "odd" : "even");
        printf("Therefore P%d = %d\n", p, code[p]);
    }

    printf("\nStep 3: Generated Hamming codeword (positions n to 1):\n");
    for (int pos = n; pos >= 1; pos--) printf("%d", code[pos]);
    printf("\n");
    printf("Position: ");
    for (int pos = n; pos >= 1; pos--) printf("%d ", pos);
    printf("\n");

    printf("\nEnter bit position to introduce an error (0 = no error): ");
    int errorPos;
    if (scanf("%d", &errorPos) != 1 || errorPos < 0 || errorPos > n) {
        printf("Invalid error position.\n");
        close(sock);
        return 1;
    }

    if (errorPos != 0) {
        code[errorPos] ^= 1;
        printf("Simulated error: flipped bit at position %d.\n", errorPos);
    } else {
        printf("No error introduced.\n");
    }

    printf("Codeword sent to server (positions n to 1): ");
    for (int pos = n; pos >= 1; pos--) printf("%d", code[pos]);
    printf("\n");

    /* Send the number of bits, then bits in position n-to-1 display order. */
    int idx = 0;
    message[idx++] = (char)('0' + (n / 100));
    message[idx++] = (char)('0' + ((n / 10) % 10));
    message[idx++] = (char)('0' + (n % 10));
    for (int pos = n; pos >= 1; pos--) message[idx++] = (char)('0' + code[pos]);
    message[idx++] = '\0';

    size_t total = (size_t)idx;
    size_t sent = 0;
    while (sent < total) {
        ssize_t bytes = send(sock, message + sent, total - sent, 0);
        if (bytes <= 0) {
            perror("send");
            close(sock);
            return 1;
        }
        sent += (size_t)bytes;
    }

    printf("Hamming codeword sent successfully.\n");
    close(sock);
    return 0;
}
