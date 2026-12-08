
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdlib.h>

#define PORT 8080
#define MAX_DATA 255
#define CHIP_SIZE 11

int sendAll(int sock, const void *buffer, size_t length)
{
    const char *p = buffer;
    while (length > 0) {
        ssize_t n = send(sock, p, length, 0);
        if (n <= 0) return -1;
        p += n;
        length -= (size_t)n;
    }
    return 0;
}

int main(void)
{
    char data[MAX_DATA + 1];
    const char barker[] = "11100010010";
    char chips[MAX_DATA * CHIP_SIZE + 1];
    size_t k = 0;

    printf("Enter binary data: ");
    if (scanf("%255s", data) != 1) return 1;

    size_t len = strlen(data);

    if (len == 0) return 1;

    for (size_t i = 0; i < len; i++) {
        if (data[i] != '0' && data[i] != '1') {
            printf("Error: Enter only 0 and 1.\n");
            return 1;
        }

        for (int j = 0; j < CHIP_SIZE; j++) {
            chips[k++] = (data[i] == '1')
                         ? barker[j]
                         : (barker[j] == '1' ? '0' : '1');
        }
    }
    chips[k] = '\0';

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    uint32_t netLength = htonl((uint32_t)k);

    if (sendAll(sock, &netLength, sizeof(netLength)) < 0 ||
        sendAll(sock, chips, k) < 0) {
        perror("send");
        close(sock);
        return 1;
    }

    printf("Original Data : %s\n", data);
    printf("Spread Chips  : %s\n", chips);

    close(sock);
    return 0;
}
