
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdlib.h>

#define PORT 8080
#define MAX_CHIPS (255 * 11)

int recvAll(int sock, void *buffer, size_t length)
{
    char *p = buffer;
    while (length > 0) {
        ssize_t n = recv(sock, p, length, 0);
        if (n <= 0) return -1;
        p += n;
        length -= (size_t)n;
    }
    return 0;
}

int main(void)
{
    const char barker[] = "11100010010";
    char chips[MAX_CHIPS + 1];
    char recovered[256];

    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, (struct sockaddr *)&address,
             sizeof(address)) < 0 ||
        listen(server, 5) < 0) {
        perror("bind/listen");
        close(server);
        return 1;
    }

    printf("DSSS server waiting on port %d...\n", PORT);

    int client = accept(server, NULL, NULL);
    if (client < 0) {
        perror("accept");
        close(server);
        return 1;
    }

    uint32_t netLength;
    if (recvAll(client, &netLength, sizeof(netLength)) < 0) {
        printf("Failed to receive length.\n");
        close(client);
        close(server);
        return 1;
    }

    uint32_t len = ntohl(netLength);

    if (len == 0 || len > MAX_CHIPS || len % 11 != 0) {
        printf("Invalid chip length.\n");
        close(client);
        close(server);
        return 1;
    }

    if (recvAll(client, chips, len) < 0) {
        printf("Incomplete chip data.\n");
        close(client);
        close(server);
        return 1;
    }

    chips[len] = '\0';

    size_t bitCount = len / 11;

    for (size_t i = 0; i < len; i++) {
        if (chips[i] != '0' && chips[i] != '1') {
            printf("Invalid chip received.\n");
            close(client);
            close(server);
            return 1;
        }
    }

    for (size_t i = 0; i < bitCount; i++) {
        int isOne = 1, isZero = 1;

        for (int j = 0; j < 11; j++) {
            char c = chips[i * 11 + j];

            if (c != barker[j]) isOne = 0;

            char inverse = barker[j] == '1' ? '0' : '1';
            if (c != inverse) isZero = 0;
        }

        if (isOne)
            recovered[i] = '1';
        else if (isZero)
            recovered[i] = '0';
        else {
            printf("Invalid or corrupted chip group %zu.\n", i + 1);
            close(client);
            close(server);
            return 1;
        }
    }

    recovered[bitCount] = '\0';

    printf("Received Chips : %s\n", chips);
    printf("Recovered Data : %s\n", recovered);

    close(client);
    close(server);
    return 0;
}
