/* Slide_S_GBN.c - Go-Back-N classroom simulation
   Loss rule: in EACH transmission burst, the packet at the user-selected
   position is lost. Packets after it arrive out of order and are discarded.
   Example GB3, 5 packets, loss position 2:
     Initial: send 1,2,3 -> 1 accepted, 2 lost, 3 discarded.
     ACK1 slides window; send new 4 -> discarded (receiver expects 2).
     Timeout 2 -> retransmit 2,3,4 -> 2 accepted, 3 lost, 4 discarded.
     ACK2 slides window; send new 5 -> discarded (receiver expects 3).
     Repeat until all packets are accepted.
   Per-packet timers are started on each transmission. The oldest unACKed
   packet's timer triggers retransmission of the outstanding window.
   Educational RTO assumption: RTO = 3 * RTT = 3 * (2*TP).
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 29085
#define MAXP 100
#define RTO_FACTOR 3.0

typedef struct {
    double tt, tp;
    int packets, window, loss_pos;
} Input;

static int recv_all(int fd, void *buf, size_t len) {
    char *p = (char *)buf;
    size_t done = 0;
    while (done < len) {
        ssize_t n = recv(fd, p + done, len - done, 0);
        if (n <= 0) return -1;
        done += (size_t)n;
    }
    return 0;
}

int main(void) {
    int sfd, cfd, opt = 1;
    struct sockaddr_in addr, cli;
    socklen_t clen = sizeof(cli);
    Input in;

    sfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd < 0) { perror("socket"); return 1; }
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (bind(sfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(sfd); return 1;
    }
    if (listen(sfd, 1) < 0) { perror("listen"); close(sfd); return 1; }

    printf("Go-Back-N receiver/server waiting on port %d...\n", PORT);
    cfd = accept(sfd, (struct sockaddr *)&cli, &clen);
    if (cfd < 0) { perror("accept"); close(sfd); return 1; }
    if (recv_all(cfd, &in, sizeof(in)) < 0) {
        printf("Failed to receive inputs.\n");
        close(cfd); close(sfd); return 1;
    }
    close(cfd);
    close(sfd);

    if (in.tt <= 0 || in.tp < 0 || in.packets < 1 || in.packets > MAXP ||
        in.window < 1 || in.window > in.packets ||
        in.loss_pos < 2 || in.loss_pos > in.window) {
        printf("Invalid inputs received.\n"); return 1;
    }

    const int N = in.packets, W = in.window, LOSS = in.loss_pos;
    const double TT = in.tt, TP = in.tp;
    const double RTT = 2.0 * TP;
    const double RTO = RTO_FACTOR * RTT;
    const double data_delay = TT + TP;
    const double ack_delay = TT + 2.0 * TP;

    int tx[MAXP + 1] = {0}, ack[MAXP + 1] = {0}, out[MAXP + 1] = {0};
    double timer_expiry[MAXP + 1] = {0};
    int base = 1, next = 1, last_sent = 0, expected = 1;
    int total_attempts = 0, delivered = 0, burst = 0;
    double now = 0.0;

    printf("\n============= INPUT / TIMER DETAILS =============\n");
    printf("TT = %.2f ms; TP = %.2f ms; RTT = 2*TP = %.2f ms\n", TT, TP, RTT);
    printf("RTO = 3*RTT = %.2f ms (classroom assumption)\n", RTO);
    printf("Packets = %d; Sender window = GB%d; Receiver window = 1\n", N, W);
    printf("Loss position = %d in each burst\n", LOSS);
    printf("Each transmitted packet gets a timer; oldest outstanding timer controls GBN.\n");
    printf("==================================================\n");

    printf("\n================= EVENT TIMELINE =================\n");
    printf("Time\tSender event\t\tReceiver event / status\n");
    printf("---------------------------------------------------\n");

    while (base <= N) {
        burst++;
        int start = base;
        int end;

        if (burst == 1) {
            end = W;
            if (end > N) end = N;
        } else {
            end = last_sent;
        }
        if (end < start) end = start;

        printf("\n--- Burst %d: sender window packets %d..%d ---\n",
               burst, start, end);

        int good_count = 0;
        int lost_packet = -1;

        /* First show all sender transmissions in chronological order. */
        double send_times[MAXP + 1] = {0};
        for (int p = start; p <= end; p++) {
            int pos = p - start + 1;
            double send_t = now + (pos - 1) * TT;
            send_times[p] = send_t;

            tx[p]++;
            total_attempts++;
            out[p] = 1;
            timer_expiry[p] = send_t + RTO;
            if (p > last_sent) last_sent = p;
            if (p >= next) next = p + 1;

            printf("%.2f\t%s P%d (try %d)\t",
                   send_t, tx[p] == 1 ? "SEND" : "RETX", p, tx[p]);
            printf("timer expires %.2f\n", timer_expiry[p]);
        }

        /* Then process receiver arrivals in time order. */
        for (int p = start; p <= end; p++) {
            int pos = p - start + 1;
            double receive_t = send_times[p] + data_delay;

            if (pos == LOSS) {
                lost_packet = p;
                printf("%.2f\t-\t\tP%d LOST; receiver still expects P%d\n",
                       receive_t, p, expected);
            } else if (lost_packet == -1 && p == expected) {
                printf("%.2f\t-\t\tP%d ACCEPTED; wait %d -> %d; ACK%d generated\n",
                       receive_t, p, expected, expected + 1, p);
                expected++;
                delivered++;
                good_count++;
            } else {
                printf("%.2f\t-\t\tP%d DISCARDED; receiver expects P%d; duplicate ACK%d\n",
                       receive_t, p, expected, expected - 1);
            }
        }

        /* Every contiguous packet before the loss generates a cumulative ACK.
           Process those ACKs in order; each ACK slides the sender window and
           immediately admits one new packet, just as in the notebook. */
        for (int k = 0; k < good_count; k++) {
            int p = base + k;
            double send_t = now + k * TT;
            double ack_t = send_t + ack_delay;
            ack[p] = 1;
            out[p] = 0;
            base = p + 1;
            printf("%.2f\tACK%d RECEIVED; slide window\tbase=%d\n", ack_t, p, base);

            if (next <= N && next <= base + W - 1) {
                int newp = next++;
                double new_send_t = ack_t;
                double new_recv_t = new_send_t + data_delay;
                tx[newp]++;
                total_attempts++;
                out[newp] = 1;
                timer_expiry[newp] = new_send_t + RTO;
                last_sent = newp;
                printf("%.2f\tSEND NEW P%d\t\t", new_send_t, newp);
                printf("arrives %.2f; receiver expects P%d\n", new_recv_t, expected);
                printf("%.2f\t-\t\tP%d DISCARDED; receiver waits for P%d\n",
                       new_recv_t, newp, expected);
            }
        }

        if (base > N) {
            now = (now + (good_count - 1) * TT) + ack_delay;
            break;
        }

        /* The first unacknowledged packet is the gap. Its own timer expires. */
        if (lost_packet >= 0) {
            now = timer_expiry[lost_packet];
            printf("%.2f\tTIMEOUT P%d; GO BACK and retransmit P%d..P%d\n",
                   now, lost_packet, base, last_sent);
        } else {
            /* If the burst had fewer packets than LOSS, all were successful. */
            if (base <= N) {
                now += ack_delay;
                continue;
            }
        }
    }

    printf("\n================== FINAL RESULT ==================\n");
    printf("Successfully received packets = %d/%d\n", delivered, N);
    printf("Total transmissions (including retransmissions) = %d\n", total_attempts);
    printf("Total completion time = %.2f ms\n", now);
    printf("TX[] = ");
    for (int i = 1; i <= N; i++) printf("%d", tx[i]);
    printf("\nACK[] = ");
    for (int i = 1; i <= N; i++) printf("%d", ack[i]);
    printf("\nOUT[] = ");
    for (int i = 1; i <= N; i++) printf("%d", out[i]);
    printf("\n===================================================\n");
    return 0;
}
