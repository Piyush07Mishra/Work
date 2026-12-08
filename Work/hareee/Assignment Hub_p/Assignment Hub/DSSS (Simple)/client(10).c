#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8000
#define N 11

int BARKER[N] = {1,0,1,1,0,1,1,1,0,0,0};

int main() {
    int s, n;
    struct sockaddr_in server;

    s = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(s, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Connection failed");
        close(s);
        return 1;
    }

    printf("Connected to DSSS Server\n");

    printf("Enter number of bits: ");
    scanf("%d", &n);

    if (n <= 0 || n > 1000) {
        printf("Invalid number of bits\n");
        close(s);
        return 1;
    }

    int bits[n], chips[n * N];

    printf("Enter bits (0 or 1):\n");

    for (int i = 0; i < n; i++) {
        scanf("%d", &bits[i]);

        if (bits[i] != 0 && bits[i] != 1) {
            printf("Invalid bit\n");
            close(s);
            return 1;
        }
    }

    printf("Original Bits: ");

    for (int i = 0; i < n; i++)
        printf("%d ", bits[i]);

    for (int i = 0; i < n; i++)
        for (int j = 0; j < N; j++)
            chips[i * N + j] = bits[i] ^ BARKER[j];

    printf("\nSpread Chips: ");

    for (int i = 0; i < n * N; i++)
        printf("%d ", chips[i]);

    int count = htonl(n);
    int net_chips[n * N];

    for (int i = 0; i < n * N; i++)
        net_chips[i] = htonl(chips[i]);

      if (send(s, &count, sizeof(count), 0) != sizeof(count) ||
        send(s, net_chips, sizeof(net_chips), 0) != sizeof(net_chips)) {
        printf("\nTransmission failed\n");
        close(s);
        return 1;
    }

    char response[100];
    int r = recv(s, response, sizeof(response) - 1, 0);

    if (r > 0) {
        response[r] = '\0';
        printf("\nServer: %s\n", response);
    }

    close(s);
    return 0;
}
