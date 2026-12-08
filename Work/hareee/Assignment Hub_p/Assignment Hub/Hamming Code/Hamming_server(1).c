#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8000
#define MAX_CODE 1024

int main() {
    int servSock, clntSock;
    int opt = 1;

    servSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (servSock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    setsockopt(servSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));

    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servAddr.sin_port = htons(PORT);

    if (bind(servSock, (struct sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
        perror("Bind failed");
        close(servSock);
        return 1;
    }

    if (listen(servSock, 5) < 0) {
        perror("Listen failed");
        close(servSock);
        return 1;
    }

    printf("Hamming Code Server listening on port %d...\n", PORT);

    struct sockaddr_in clntAddr;
    socklen_t clntLen = sizeof(clntAddr);

    clntSock = accept(servSock, (struct sockaddr *)&clntAddr, &clntLen);

    if (clntSock < 0) {
        perror("Accept failed");
        close(servSock);
        return 1;
    }

    char code[MAX_CODE];
    int received = 0;
    int complete = 0;

    while (received < MAX_CODE - 1) {
        char ch;
        ssize_t bytes = recv(clntSock, &ch, 1, 0);

        if (bytes <= 0) {
            break;
        }

        if (ch == '\0') {
            complete = 1;
            break;
        }

        code[received] = ch;
        received++;
    }

    code[received] = '\0';

    if (complete == 0 || received == 0) {
        printf("Invalid or incomplete codeword received.\n");
        close(clntSock);
        close(servSock);
        return 1;
    }

    int n = (int)strlen(code);

    for (int i = 0; i < n; i++) {
        if (code[i] != '0' && code[i] != '1') {
            printf("Invalid codeword received.\n");
            close(clntSock);
            close(servSock);
            return 1;
        }
    }

    printf("Received Hamming Codeword: %s\n", code);

    int c[MAX_CODE] = {0};

    for (int i = 1; i <= n; i++) {
        c[i] = code[i - 1] - '0';
    }

    int syndrome = 0;

    for (int p = 1; p <= n; p *= 2) {
        int x = 0;

        for (int j = 1; j <= n; j++) {
            if ((j & p) != 0) {
                x ^= c[j];
            }
        }

        if (x != 0) {
            syndrome += p;
        }

        if (p > n / 2) {
            break;
        }
    }

    if (syndrome == 0) {
        printf("No error detected in received codeword.\n");
    } else if (syndrome <= n) {
        printf("Error detected at bit position: %d\n", syndrome);

        c[syndrome] ^= 1;

        printf("Corrected Codeword: ");

        for (int i = 1; i <= n; i++) {
            printf("%d", c[i]);
        }

        printf("\n");
    } else {
        printf("Invalid syndrome: %d. Error cannot be corrected reliably.\n",
               syndrome);

        close(clntSock);
        close(servSock);
        return 1;
    }

    printf("Extracted Original Data: ");

    for (int i = 1; i <= n; i++) {
        if ((i & (i - 1)) != 0) {
            printf("%d", c[i]);
        }
    }

    printf("\n");

    close(clntSock);
    close(servSock);

    return 0;
}