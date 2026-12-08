/* Slide_C_GBN.c - Go-Back-N client */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 29085

typedef struct {
    double tt, tp;
    int packets, window, loss_pos;
} Input;

static int send_all(int fd, const void *buf, size_t len) {
    const char *p = (const char *)buf;
    size_t done = 0;
    while (done < len) {
        ssize_t n = send(fd, p + done, len - done, 0);
        if (n <= 0) return -1;
        done += (size_t)n;
    }
    return 0;
}

int main(void) {
    Input in;
    int sock;
    struct sockaddr_in server;

    printf("===== GO-BACK-N ARQ SIMULATION =====\n");
    printf("Transmission time TT (ms): ");
    if (scanf("%lf", &in.tt) != 1) return 1;
    printf("Propagation time TP (ms): ");
    if (scanf("%lf", &in.tp) != 1) return 1;
    printf("Total number of packets: ");
    if (scanf("%d", &in.packets) != 1) return 1;
    printf("Sender window size (e.g. 3 for GB3): ");
    if (scanf("%d", &in.window) != 1) return 1;
    printf("Which position in each burst is lost? (2 = every 2nd): ");
    if (scanf("%d", &in.loss_pos) != 1) return 1;

    if (in.tt <= 0 || in.tp < 0 || in.packets < 1 || in.packets > 100 ||
        in.window < 1 || in.window > in.packets ||
        in.loss_pos < 2 || in.loss_pos > in.window) {
        printf("Invalid input. Use TT>0, TP>=0, packets 1..100, ");
        printf("window 1..packets, and loss position 2..window.\n");
        return 1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("connect"); close(sock); return 1;
    }
    if (send_all(sock, &in, sizeof(in)) < 0) {
        perror("send"); close(sock); return 1;
    }

    printf("\nInputs sent. Check the server terminal for the complete timeline.\n");
    close(sock);
    return 0;
}
