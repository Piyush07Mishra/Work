/* Slide_C.c - Selective Repeat / sliding-window calculation client
   Input times are in milliseconds. Start Slide_S server first. */
#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 29081

static int send_all(int fd, const void *buf, size_t len) {
    const char *p = (const char *)buf;
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, p + sent, len - sent, 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

int main(void) {
    int sock;
    struct sockaddr_in server;
    double TT, TP;

    printf("Enter Transmission Time (TT) in ms: ");
    if (scanf("%lf", &TT) != 1) return 1;

    printf("Enter Propagation Time (TP) in ms: ");
    if (scanf("%lf", &TP) != 1) return 1;

    if (TT <= 0.0 || TP < 0.0) {
        printf("Invalid input: TT must be > 0 and TP must be >= 0.\n");
        return 1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    if (send_all(sock, &TT, sizeof(TT)) < 0 ||
        send_all(sock, &TP, sizeof(TP)) < 0) {
        perror("send");
        close(sock);
        return 1;
    }

    printf("\nInputs sent to server successfully.\n");
    close(sock);
    return 0;
}
