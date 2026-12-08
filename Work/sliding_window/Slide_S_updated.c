/* Slide_S.c - Generic sliding-window timeline server
   Assumption matching the practical's timeline:
   - TT and TP are in milliseconds.
   - RTT = 2 * TP.
   - First packet is sent at t = TT.
   - ACK for a packet returns at send_time + RTT.
   - A freed window slot can be used at the ACK time.
   - O means packets not yet transmitted.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 29081
#define EPS 1e-7
#define MAX_PACKETS 1000000

static int recv_all(int fd, void *buf, size_t len) {
    char *p = (char *)buf;
    size_t got = 0;
    while (got < len) {
        ssize_t n = recv(fd, p + got, len - got, 0);
        if (n <= 0) return -1;
        got += (size_t)n;
    }
    return 0;
}

static int nearly_equal(double a, double b) {
    return fabs(a - b) < EPS;
}

int main(void) {
    int server_sock, client_sock;
    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);
    double TT, TP, a, RTT;
    int max_packets, n, sequence_numbers, window_size;
    double *send_time = NULL, *ack_time = NULL;
    double *times = NULL;
    size_t time_count = 0, capacity;
    double final_time;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) { perror("socket"); return 1; }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_sock, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("bind"); close(server_sock); return 1;
    }
    if (listen(server_sock, 5) < 0) {
        perror("listen"); close(server_sock); return 1;
    }

    printf("Server waiting on port %d...\n", PORT);
    client_sock = accept(server_sock, (struct sockaddr *)&client, &client_len);
    if (client_sock < 0) {
        perror("accept"); close(server_sock); return 1;
    }

    if (recv_all(client_sock, &TT, sizeof(TT)) < 0 ||
        recv_all(client_sock, &TP, sizeof(TP)) < 0) {
        printf("Could not receive input values.\n");
        close(client_sock); close(server_sock); return 1;
    }
    close(client_sock);
    close(server_sock);

    if (TT <= 0.0 || TP < 0.0) {
        printf("Invalid input received.\n");
        return 1;
    }

    a = TP / TT;
    max_packets = (int)floor(1.0 + 2.0 * a + EPS);
    if (max_packets < 1 || max_packets > MAX_PACKETS) {
        printf("Calculated packet count is outside supported range (1..%d).\n",
               MAX_PACKETS);
        return 1;
    }

    n = (int)floor(log((double)max_packets) / log(2.0) + EPS);
    sequence_numbers = 1 << n;
    window_size = (max_packets < sequence_numbers)
                    ? max_packets : sequence_numbers;

    RTT = 2.0 * TP;

    send_time = (double *)malloc((size_t)max_packets * sizeof(double));
    ack_time = (double *)malloc((size_t)max_packets * sizeof(double));
    if (!send_time || !ack_time) {
        printf("Memory allocation failed.\n");
        free(send_time); free(ack_time); return 1;
    }

    /* Schedule each packet. If the window is full, wait for the
       ACK of the oldest outstanding packet. */
    for (int i = 0; i < max_packets; i++) {
        double earliest_send = (i == 0) ? TT : send_time[i - 1] + TT;
        if (i >= window_size && earliest_send < ack_time[i - window_size])
            earliest_send = ack_time[i - window_size];

        send_time[i] = earliest_send;
        ack_time[i] = send_time[i] + RTT;
    }

    final_time = ack_time[max_packets - 1];

    /* Add regular TT-spaced rows (so idle times show '-') plus every
       exact send/ACK event time. */
    capacity = (size_t)(final_time / TT) + 3u +
               (size_t)max_packets * 2u;
    times = (double *)malloc(capacity * sizeof(double));
    if (!times) {
        printf("Memory allocation failed.\n");
        free(send_time); free(ack_time); return 1;
    }

    for (double t = 0.0; t < final_time - EPS; t += TT) {
        if (time_count < capacity) times[time_count++] = t;
        else break;
    }
    if (time_count < capacity) times[time_count++] = final_time;
    for (int i = 0; i < max_packets; i++) {
        if (time_count + 2 <= capacity) {
            times[time_count++] = send_time[i];
            times[time_count++] = ack_time[i];
        }
    }

    /* Sort event times. */
    for (size_t i = 0; i < time_count; i++) {
        for (size_t j = i + 1; j < time_count; j++) {
            if (times[j] < times[i]) {
                double tmp = times[i];
                times[i] = times[j];
                times[j] = tmp;
            }
        }
    }

    printf("\n========== SLIDING WINDOW OUTPUT ==========\n");
    printf("TT = %.2f ms\nTP = %.2f ms\n", TT, TP);
    printf("a = TP/TT = %.4f\n", a);
    printf("RTT = 2*TP = %.2f ms\n", RTT);
    printf("Maximum Packets = floor(1 + 2a) = %d\n", max_packets);
    printf("Sequence number bits = %d\n", n);
    printf("Sequence number space = %d\n", sequence_numbers);
    printf("Window Size = min(Maximum Packets, 2^n) = %d\n\n",
       window_size);

    printf("Time(ms)\tT(C1)\tT(C2)\tA(ACK received)\tO(Not sent)\n");
    printf("---------------------------------------------------------------\n");

    /* T(C1)/T(C2): outstanding packets in cycle 1/cycle 2.
       A: cumulative ACKs received. O: packets not yet transmitted. */
    int outstanding_c1 = 0;
    int outstanding_c2 = 0;
    int cumulative_acks = 0;
    int cumulative_sent = 0;

    for (size_t k = 0; k < time_count; ) {
    double t = times[k];
    while (k < time_count && nearly_equal(times[k], t)) k++;

    /* ACKs arriving at this time free window slots first. */
    for (int i = 0; i < max_packets; i++) {
        if (nearly_equal(ack_time[i], t)) {
            int cycle = (i / sequence_numbers) + 1;
            if (cycle == 1) outstanding_c1--;
            else if (cycle == 2) outstanding_c2--;
            cumulative_acks++;
        }
    }

    /* Then count packets transmitted at this time. */
    for (int i = 0; i < max_packets; i++) {
        if (nearly_equal(send_time[i], t)) {
            int cycle = (i / sequence_numbers) + 1;
            if (cycle == 1) outstanding_c1++;
            else if (cycle == 2) outstanding_c2++;
            cumulative_sent++;
        }
    }

    printf("%8.2f\t%5d\t%5d\t%14d\t%8d\n",
           t, outstanding_c1, outstanding_c2,
           cumulative_acks, max_packets - cumulative_sent);
    }

    printf("\nTotal Time = %.2f ms\n", final_time);
    printf("===========================================\n");
    printf("T(C1)/T(C2) = outstanding packets in cycle 1/cycle 2.\n");
    printf("A = cumulative ACKs received; O = packets not yet sent.\n");
    printf("This follows the requested window formula.\n");
    printf("Note: textbook Selective Repeat normally uses W <= 2^(n-1).\n");

    free(send_time);
    free(ack_time);
    free(times);
    return 0;
}
