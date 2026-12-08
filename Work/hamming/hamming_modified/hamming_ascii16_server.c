#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8000
#define DATA_BITS 16
#define PARITY_BITS 5
#define CODE_BITS (DATA_BITS + PARITY_BITS)

int isPowerOfTwo(int x) {
    return x > 0 && (x & (x - 1)) == 0;
}

int main(void) {
    int serverSock, clientSock, opt = 1;
    struct sockaddr_in serverAddr, clientAddr;
    socklen_t clientLen = sizeof(clientAddr);
    char message[CODE_BITS + 5];
    int received = 0;
    int code[CODE_BITS + 1] = {0};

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

    printf("16-bit ASCII Hamming Code Server listening on port %d...\n", PORT);
    clientSock = accept(serverSock, (struct sockaddr *)&clientAddr, &clientLen);
    if (clientSock < 0) {
        perror("accept");
        close(serverSock);
        return 1;
    }

    while (received < CODE_BITS + 3) {
        char ch;
        ssize_t bytes = recv(clientSock, &ch, 1, 0);
        if (bytes <= 0) break;
        if (ch == '\0') break;
        message[received++] = ch;
    }
    message[received] = '\0';

    if (received != CODE_BITS + 3 ||
        message[0] != '0' || message[1] != '2' || message[2] != '1') {
        printf("Invalid or incomplete codeword received.\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    for (int i = 0; i < CODE_BITS; i++) {
        char bit = message[3 + i];
        if (bit != '0' && bit != '1') {
            printf("Invalid non-binary bit received.\n");
            close(clientSock);
            close(serverSock);
            return 1;
        }
        code[CODE_BITS - i] = bit - '0';
    }

    printf("\n========== 16-BIT ASCII HAMMING ERROR DETECTION & CORRECTION ==========\n");
    printf("Received codeword (positions 21 to 1): ");
    for (int pos = CODE_BITS; pos >= 1; pos--) printf("%d", code[pos]);
    printf("\n\nStep 1: Received bits with positions:\n");
    for (int pos = CODE_BITS; pos >= 1; pos--) {
        printf("Position %2d = %d%s\n", pos, code[pos],
               isPowerOfTwo(pos) ? " (parity bit)" : " (data bit)");
    }

    printf("\nStep 2: Recalculate even parity checks and form syndrome.\n");
    int syndrome = 0;
    for (int k = 0; k < PARITY_BITS; k++) {
        int p = 1 << k;
        int count = 0;
        printf("P%d checks positions: ", p);
        for (int pos = 1; pos <= CODE_BITS; pos++) {
            if ((pos & p) != 0) {
                printf("%d ", pos);
                count += code[pos];
            }
        }
        int check = count % 2;
        printf("\nNumber of 1s = %d (%s), parity result = %d\n",
               count, (check) ? "odd" : "even", check);
        if (check != 0) syndrome += p;
        printf("P%d check bit = %d\n\n", p, check);
    }

    printf("Syndrome bits (P16 P8 P4 P2 P1) = ");
    for (int k = PARITY_BITS - 1; k >= 0; k--) {
        printf("%d", (syndrome & (1 << k)) ? 1 : 0);
    }
    printf("\nDecimal syndrome = %d\n", syndrome);

    if (syndrome == 0) {
        printf("No error detected. Received codeword is valid.\n");
    } else if (syndrome <= CODE_BITS) {
        printf("Error detected at bit position %d.\n", syndrome);
        printf("Correcting by flipping bit %d: %d -> %d\n",
               syndrome, code[syndrome], code[syndrome] ^ 1);
        code[syndrome] ^= 1;
        printf("Corrected codeword (positions 21 to 1): ");
        for (int pos = CODE_BITS; pos >= 1; pos--) printf("%d", code[pos]);
        printf("\n");
    } else {
        printf("Syndrome is outside the 21-bit codeword; cannot correct reliably.\n");
        close(clientSock);
        close(serverSock);
        return 1;
    }

    printf("\nStep 3: Extract 16 original data bits (skip parity positions 1,2,4,8,16):\n");
    int recovered[DATA_BITS];
    int j = 0;
    for (int pos = 1; pos <= CODE_BITS; pos++) {
        if (!isPowerOfTwo(pos)) recovered[j++] = code[pos];
    }

    printf("Recovered 16-bit data: ");
    for (int i = 0; i < DATA_BITS; i++) printf("%d", recovered[i]);
    printf("\n");

    unsigned char chars[2] = {0, 0};
    for (int c = 0; c < 2; c++) {
        for (int b = 0; b < 8; b++) {
            chars[c] = (unsigned char)((chars[c] << 1) | recovered[c * 8 + b]);
        }
    }

    printf("Character 1: ASCII decimal = %u, character = '%c'\n",
           (unsigned int)chars[0], chars[0]);
    printf("Character 2: ASCII decimal = %u, character = '%c'\n",
           (unsigned int)chars[1], chars[1]);
    printf("Recovered original 2-character message: %c%c\n", chars[0], chars[1]);

    close(clientSock);
    close(serverSock);
    return 0;
}
