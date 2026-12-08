/* Slide_C_1bit.c
   Client for 1-Bit Sliding Window / Stop-and-Wait ARQ practical.
   Inputs: TT (ms), TP (ms), number of frames.
   Starts the receiver/server and sends the simulation inputs.
*/
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 29082

typedef struct {
    double tt;
    double tp;
    int frames;
} SimulationInput;

static int send_all(int fd, const void *buffer, size_t length) {
    const char *p = (const char *)buffer;
    size_t sent = 0;
    while (sent < length) {
        ssize_t n = send(fd, p + sent, length - sent, 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

int main(void) {
    int sock;
    struct sockaddr_in server;
    SimulationInput input;

    printf("===== 1-BIT SLIDING WINDOW (STOP-AND-WAIT ARQ) =====\n");
    printf("Enter Transmission Time TT (ms): ");
    if (scanf("%lf", &input.tt) != 1) return 1;

    printf("Enter Propagation Time TP (ms): ");
    if (scanf("%lf", &input.tp) != 1) return 1;

    printf("Enter number of frames: ");
    if (scanf("%d", &input.frames) != 1) return 1;

    if (input.tt <= 0 || input.tp < 0 || input.frames <= 0 ||
        input.frames > 10000) {
        printf("Invalid input. TT must be > 0, TP >= 0, frames 1..10000.\n");
        return 1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    if (inet_pton(AF_INET, "127.0.0.1", &server.sin_addr) != 1) {
        printf("Invalid server address.\n");
        close(sock);
        return 1;
    }

    printf("\nConnecting to receiver/server...\n");
    if (connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("connect");
        close(sock);
        return 1;
    }

    if (send_all(sock, &input, sizeof(input)) < 0) {
        perror("send");
        close(sock);
        return 1;
    }

    printf("Simulation inputs sent successfully.\n");
    printf("TT = %.2f ms, TP = %.2f ms, Frames = %d\n",
           input.tt, input.tp, input.frames);
    printf("See the server terminal for Sender and Receiver window timelines.\n");

    close(sock);
    return 0;
}
