#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>

#define PORT 8080

typedef struct {
    int seq;
    int n;
} Frame;

typedef struct {
    int ack;
} ACK;  


int send_all(int sock, void *buffer, size_t size)
{
    size_t sent = 0;

    while (sent < size) {
        ssize_t n = send(sock, (char *)buffer + sent,
                         size - sent, 0);

        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            return -1;
        }

        sent += n;
    }

    return 0;
}


int recv_all(int sock, void *buffer, size_t size)
{
    size_t received = 0;

    while (received < size) {
        ssize_t n = recv(sock, (char *)buffer + received,
                         size - received, 0);

        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            return -1;
        }

        received += n;
    }

    return 0;
}


int wait_for_ack(int sock, double timeout, ACK *ack)
{
    fd_set readfds;
    struct timeval tv;

    FD_ZERO(&readfds);
    FD_SET(sock, &readfds);

    tv.tv_sec = (int)timeout;
    tv.tv_usec = (int)((timeout - tv.tv_sec) * 1000000);

    int result = select(sock + 1, &readfds, NULL, NULL, &tv);

    if (result == 0)
        return 0;  

    if (result < 0) {
        if (errno == EINTR)
            return 0;
        return -1;
    }

    if (recv_all(sock, ack, sizeof(*ack)) < 0)
        return -1;

    return 1;  
}

int main(void)
{
    int n, sock;
    double Tt, Tp, Tproc, Tack;
    double RTT, timeout;

    printf("Number of frames (n)                 : ");
    scanf("%d", &n);

    printf("Transmission delay Tt (sec)          : ");
    scanf("%lf", &Tt);

    printf("Propagation delay Tp (sec)            : ");
    scanf("%lf", &Tp);

    printf("Processing delay Tproc (sec)          : ");
    scanf("%lf", &Tproc);

    printf("ACK transmission delay Tack (sec)     : ");
    scanf("%lf", &Tack);

    if (n <= 0 || Tt < 0 || Tp < 0 ||
        Tproc < 0 || Tack < 0) {
        printf("Invalid input. Use a positive frame count and non-negative delays.\n");
        return 1;
    }

    RTT = Tt + (2 * Tp) + Tproc + Tack;
    timeout = 3 * RTT;

    printf("\nRTT = %.3f seconds\n", RTT);
    printf("Timeout = 3 * RTT = %.3f seconds\n\n", timeout);

    
    sock = socket(AF_INET, SOCK_STREAM, 0);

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

    printf("Connected to receiver.\n");

    for (int i = 1; i <= n; i++) {
        Frame frame;
        ACK ack;

        frame.n = i;
        frame.seq = (i - 1) % 2;

        int acknowledged = 0;
        int attempt = 0;

        while (!acknowledged) {
            attempt++;

            printf("\nSending frame %d, sequence number %d (attempt %d)\n",
                   i, frame.seq, attempt);

            if (send_all(sock, &frame, sizeof(frame)) < 0) {
                printf("Failed to send frame.\n");
                close(sock);
                return 1;
            }

            printf("Waiting for ACK...\n");

            int result = wait_for_ack(sock, timeout, &ack);

            if (result == 1) {
                if (ack.ack == frame.seq) {
                    printf("ACK %d received. Frame %d acknowledged.\n",
                           ack.ack, i);
                    acknowledged = 1;
                } else {
                    printf("Unexpected ACK received. Waiting again.\n");
                }
            } else if (result == 0) {
                printf("Timeout! Retransmitting frame %d.\n", i);
            } else {
                printf("Error receiving ACK or connection closed.\n");
                close(sock);
                return 1;
            }
        }
    }

    printf("\nAll frames sent and acknowledged successfully.\n");

    close(sock);
    return 0;
}