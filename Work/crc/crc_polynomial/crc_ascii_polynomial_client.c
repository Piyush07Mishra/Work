#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>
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
    for (int i = 0; i < 2; i++)
        for (int b = 7; b >= 0; b--)
            bits[pos++] = ((message[i] >> b) & 1) ? '1' : '0';
    bits[pos] = '\0';
}

/* Convert a polynomial such as x^4+x^3+x^2+1 into 11011.
   Coefficients are written from highest power down to x^0. */
int polynomialToKey(const char *poly, char *key, int *degree) {
    int powers[MAX_BITS] = {0};
    char cleaned[MAX_BITS];
    int n = 0, maxPower = -1;

    for (int i = 0; poly[i]; i++) {
        if (!isspace((unsigned char)poly[i])) {
            if (n >= MAX_BITS - 1) return 0;
            cleaned[n++] = poly[i];
        }
    }
    cleaned[n] = '\0';
    if (n == 0) return 0;

    char *token = strtok(cleaned, "+");
    while (token) {
        int power;
        if (strcmp(token, "1") == 0) {
            power = 0;
        } else if (strcmp(token, "x") == 0 || strcmp(token, "X") == 0) {
            power = 1;
        } else if ((token[0] == 'x' || token[0] == 'X') && token[1] == '^') {
            char *end;
            long value = strtol(token + 2, &end, 10);
            if (*end != '\0' || value < 0 || value >= MAX_BITS) return 0;
            power = (int)value;
        } else {
            return 0;
        }

        if (powers[power]) return 0; /* reject repeated terms */
        powers[power] = 1;
        if (power > maxPower) maxPower = power;
        token = strtok(NULL, "+");
    }

    if (maxPower < 1 || maxPower >= MAX_BITS || !powers[maxPower]) return 0;

    int pos = 0;
    for (int p = maxPower; p >= 0; p--)
        key[pos++] = powers[p] ? '1' : '0';
    key[pos] = '\0';
    *degree = maxPower;
    return 1;
}

/* Modulo-2 polynomial division: XOR the divisor when the current leading bit is 1. */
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

int main(void) {
    int sock, errorPos, degree;
    struct sockaddr_in server;
    char message[128], data[DATA_BITS + 1], polynomial[MAX_BITS], key[MAX_BITS + 1];
    char appended[MAX_BITS + 1], remainder[MAX_BITS + 1], frame[MAX_BITS + 1];

    printf("========== CRC ASCII SENDER / CLIENT ==========\n");
    printf("Enter exactly 2 ASCII characters: ");
    if (!fgets(message, sizeof(message), stdin)) return 1;
    message[strcspn(message, "\r\n")] = '\0';
    if (strlen(message) != 2) {
        printf("Please enter exactly two characters.\n");
        return 1;
    }

    printf("\nStep 1: Convert characters into 8-bit ASCII binary.\n");
    for (int i = 0; i < 2; i++) {
        printf("'%c' ASCII = %u, Binary = ", message[i], (unsigned char)message[i]);
        for (int b = 7; b >= 0; b--)
            printf("%d", (((unsigned char)message[i] >> b) & 1));
        printf("\n");
    }
    asciiToBinary((unsigned char *)message, data);
    printf("Combined 16-bit ASCII data = %s\n", data);

    printf("\nEnter generator polynomial (example x^4+x^3+x^2+1): ");
    if (!fgets(polynomial, sizeof(polynomial), stdin)) return 1;
    polynomial[strcspn(polynomial, "\r\n")] = '\0';
    if (!polynomialToKey(polynomial, key, &degree)) {
        printf("Invalid polynomial. Use terms like x^4+x^3+x^2+1, with highest power first or any order.\n");
        return 1;
    }

    int m = DATA_BITS;
    int k = (int)strlen(key);
    printf("\nStep 2: Generator polynomial = %s\n", polynomial);
    printf("Step 3: Highest power (degree) = %d\n", degree);
    printf("Step 4: Coefficients from x^%d down to x^0 = %s\n", degree, key);
    printf("        This binary coefficient string is the CRC divisor.\n");
    printf("Step 5: Append degree = %d zeros to the 16-bit data.\n", degree);

    strcpy(appended, data);
    for (int i = 0; i < degree; i++) appended[m + i] = '0';
    appended[m + degree] = '\0';
    printf("Data after appending zeros = %s\n", appended);

    printf("\nStep 6: Divide using modulo-2 XOR.\n");
    crcDivision(appended, key, remainder);
    printf("\nCRC remainder = %s\n", remainder);

    strcpy(frame, data);
    strcat(frame, remainder);
    printf("\nStep 7: Final codeword = original data + CRC remainder\n");
    printf("%s + %s = %s\n", data, remainder, frame);

    printf("\nEnter bit position to introduce an error (0 = no error, 1-%d): ", m + degree);
    if (scanf("%d", &errorPos) != 1 || errorPos < 0 || errorPos > m + degree) {
        printf("Invalid error position.\n");
        return 1;
    }
    if (errorPos > 0) {
        int index = errorPos - 1;
        frame[index] = (frame[index] == '0') ? '1' : '0';
        printf("Simulated transmission error: flipped bit %d.\n", errorPos);
    }
    printf("Codeword actually sent = %s\n", frame);

    uint32_t lengths[3] = {
        htonl((uint32_t)strlen(data)),
        htonl((uint32_t)strlen(key)),
        htonl((uint32_t)strlen(frame))
    };

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("connect"); close(sock); return 1;
    }
    if (!sendAll(sock, lengths, sizeof(lengths)) ||
        !sendAll(sock, data, strlen(data)) ||
        !sendAll(sock, key, strlen(key)) ||
        !sendAll(sock, frame, strlen(frame))) {
        perror("send"); close(sock); return 1;
    }

    printf("\nSent ASCII data, polynomial divisor and CRC codeword to server.\n");
    close(sock);
    return 0;
}
