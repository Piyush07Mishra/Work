#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define MAX_DATA 900
#define MAX_CODE 1024

int main() {
    int clientSock = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (clientSock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));

    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    servAddr.sin_port = htons(8000);

    if (connect(clientSock, (struct sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
        perror("Connection failed");
        close(clientSock);
        return 1;
    }

    char data[MAX_DATA + 1];

    printf("Enter binary data: ");

    if (scanf("%900s", data) != 1) {
        printf("Invalid input.\n");
        close(clientSock);
        return 1;
    }

    int m = strlen(data);

    for (int i = 0; i < m; i++) {
        if (data[i] != '0' && data[i] != '1') {
            printf("Enter binary digits only.\n");
            close(clientSock);
            return 1;
        }
    }

    int r = 0;

    while ((1U << r) < (unsigned int)(m + r + 1)) {
        r++;
    }

    int n = m + r;
    int c[MAX_CODE] = {0};

    for (int i = 1, j = 0; i <= n; i++) {
        if ((i & (i - 1)) != 0) {
            c[i] = data[j++] - '0';
        }
    }

    for (int i = 0; i < r; i++) {
        int p = 1 << i;
        int x = 0;

        for (int j = 1; j <= n; j++) {
            if ((j & p) != 0 && j != p) {
                x ^= c[j];
            }
        }

        c[p] = x;
    }

    char code[MAX_CODE];

    for (int i = 1; i <= n; i++) {
        code[i - 1] = c[i] + '0';
    }

    code[n] = '\0';

    printf("Number of data bits: %d\n", m);
    printf("Number of parity bits: %d\n", r);
    printf("Total codeword bits: %d\n", n);
    printf("Generated Hamming Codeword: %s\n", code);

    size_t len = strlen(code) + 1;
    size_t sent = 0;

    while (sent < len) {
        ssize_t bytes = send(clientSock, code + sent, len - sent, 0);

        if (bytes <= 0) {
            perror("Send failed");
            close(clientSock);
            return 1;
        }

        sent += (size_t)bytes;
    }

    printf("Codeword sent to server successfully.\n");

    close(clientSock);
    return 0;
}