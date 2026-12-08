#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8000
#define N 11

int BARKER[N] = {1,0,1,1,0,1,1,1,0,0,0};

int main() {
    int s, c, n;
    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    s = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(s, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("Bind failed");
        close(s);
        return 1;
    }

    listen(s, 5);
    printf("DSSS Server listening on port %d...\n", PORT);

    c = accept(s, (struct sockaddr *)&client, &len);

    if (c < 0) {
        perror("Accept failed");
        close(s);
        return 1;
    }

    int count;

    if (recv(c, &count, sizeof(count), MSG_WAITALL) != sizeof(count)) {
        printf("Failed to receive bit count\n");
        close(c);
        close(s);
        return 1;
    }

    n = ntohl(count);

    if (n <= 0 || n > 1000) {
        printf("Invalid bit count\n");
        close(c);
        close(s);
        return 1;
    }

    int chips[n * N];

    if (recv(c, chips, sizeof(chips), MSG_WAITALL) != sizeof(chips)) {
        printf("Failed to receive chips\n");
        close(c);
        close(s);
        return 1;
    }

    printf("Received Chips: ");

    for (int i = 0; i < n * N; i++) {
        chips[i] = ntohl(chips[i]);
        printf("%d ", chips[i]);
    }

    printf("\nRecovered Bits: ");

    for (int i = 0; i < n; i++) {
        int ones = 0;

        for (int j = 0; j < N; j++)
            ones += chips[i * N + j] ^ BARKER[j];

        printf("%d ", ones >= 6 ? 1 : 0);
    }

    char response[] = "DSSS received and despread successfully";

    send(c, response, sizeof(response), 0);

    printf("\n");

    close(c);
    close(s);

    return 0;
}