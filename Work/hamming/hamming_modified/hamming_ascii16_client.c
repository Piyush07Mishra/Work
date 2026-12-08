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
    int sock;
    struct sockaddr_in server;
    char input[3];
    int data[DATA_BITS];
    int code[CODE_BITS + 1] = {0};
    char message[CODE_BITS + 4];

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

    printf("Enter exactly 2 ASCII characters: ");
    if (scanf("%2s", input) != 1 || strlen(input) != 2) {
        printf("Please enter exactly 2 characters.\n");
        close(sock);
        return 1;
    }

    printf("\n========== 16-BIT ASCII HAMMING CODE GENERATION ==========\n");
    printf("Character 1: '%c'  ASCII decimal = %d  Binary = ", input[0], (unsigned char)input[0]);
    for (int b = 7; b >= 0; b--) printf("%d", (((unsigned char)input[0] >> b) & 1));
    printf("\n");

    printf("Character 2: '%c'  ASCII decimal = %d  Binary = ", input[1], (unsigned char)input[1]);
    for (int b = 7; b >= 0; b--) printf("%d", (((unsigned char)input[1] >> b) & 1));
    printf("\n");

    for (int c = 0; c < 2; c++) {
        for (int b = 7; b >= 0; b--) {
            data[c * 8 + (7 - b)] = (((unsigned char)input[c] >> b) & 1);
        }
    }

    printf("\n16-bit data (ASCII of both characters): ");
    for (int i = 0; i < DATA_BITS; i++) printf("%d", data[i]);
    printf("\n");

    printf("\nStep 1: Calculate parity bits.\n");
    printf("2^r >= m + r + 1; m = 16\n");
    printf("2^5 = 32 >= 16 + 5 + 1 = 22, therefore r = 5\n");
    printf("Total codeword bits = 16 + 5 = 21\n");

    printf("\nStep 2: Place parity bits at positions 1, 2, 4, 8, 16.\n");
    printf("Place 16 data bits in remaining positions.\n");
    int j = 0;
    for (int pos = 1; pos <= CODE_BITS; pos++) {
        if (isPowerOfTwo(pos)) {
            code[pos] = 0;
            printf("Position %2d: P%d (reserved)\n", pos, pos);
        } else {
            code[pos] = data[j];
            printf("Position %2d: data bit %d\n", pos, data[j]);
            j++;
        }
    }

    printf("\nStep 3: Calculate each even-parity bit.\n");
    for (int k = 0; k < PARITY_BITS; k++) {
        int p = 1 << k;
        int count = 0;
        printf("P%d checks positions: ", p);
        for (int pos = 1; pos <= CODE_BITS; pos++) {
            if ((pos & p) != 0 && pos != p) {
                printf("%d ", pos);
                count += code[pos];
            }
        }
        code[p] = count % 2;
        printf("\nNumber of 1s excluding P%d = %d (%s)\n",
               p, count, (count % 2) ? "odd" : "even");
        printf("Therefore P%d = %d\n", p, code[p]);
    }

    printf("\nGenerated Hamming codeword (positions 21 to 1):\n");
    for (int pos = CODE_BITS; pos >= 1; pos--) printf("%d", code[pos]);
    printf("\nPosition: ");
    for (int pos = CODE_BITS; pos >= 1; pos--) printf("%2d ", pos);
    printf("\n");

    int errorPos;
    printf("\nEnter bit position to introduce error (0 = no error, 1-21 = error): ");
    if (scanf("%d", &errorPos) != 1 || errorPos < 0 || errorPos > CODE_BITS) {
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

    printf("Codeword sent to server (positions 21 to 1): ");
    for (int pos = CODE_BITS; pos >= 1; pos--) printf("%d", code[pos]);
    printf("\n");

    /* Three decimal digits for code length, followed by bits, then NUL. */
    int idx = 0;
    message[idx++] = '0';
    message[idx++] = '2';
    message[idx++] = '1';
    for (int pos = CODE_BITS; pos >= 1; pos--) message[idx++] = (char)('0' + code[pos]);
    message[idx++] = '\0';

    size_t total = (size_t)idx, sent = 0;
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
