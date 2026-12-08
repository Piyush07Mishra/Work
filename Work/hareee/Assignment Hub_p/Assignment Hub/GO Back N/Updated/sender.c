/* Go-Back-N  -  SENDER
 * compile : gcc sender.c -o sender -lm
 * run     : ./sender        (start ./receiver first)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>

#define SERVER_IP  "127.0.0.1"
#define PORT       8080
#define SCALE_MS   100          /* 1 simulated second = 100 ms real time */
#define MAXLOST    50
#define JITTER     0.1          /* tiny allowance (sim sec) for socket/OS delay, not part of the formulas */

#define CFG      1
#define CFG_ACK  2
#define DATA     3
#define ACK      4

/* sent once at the start so the receiver knows the delays and loss model */
struct config {
    int type;
    int n, mod, loss_mode, loss_n, nforced, forced[MAXLOST];
    double tt, tp, tproc, tack, data_loss, ack_loss;
};

struct packet {
    int type, seq, id, attempt, winpos;
};

int fd;
int n, W, M;
int total_sent = 0;                 /* every transmission, including resends */
int base = 0, next = 0, high = 0;   /* high = how many packets were sent at least once */
double start;

double real_now() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

double sim_now() {
    return (real_now() - start) / (SCALE_MS / 1000.0);
}

void row() {
    printf("%.1f\t\t%d\t\t%d\t\t%d\n", sim_now(), next - base, n - high, base);
    fflush(stdout);
}

void receiver_down() {
    printf("\nReceiver is not running. Start ./receiver first.\n");
    exit(1);
}

int main() {
    struct config c;
    memset(&c, 0, sizeof c);
    c.type = CFG;

    double Tt, Tp, Tproc, Tack;
    int mode, loss_n = 0;
    double dloss = 0, aloss = 0;

    /* ---------------- inputs ---------------- */
    printf("Number of packets : ");           scanf("%d", &n);
    printf("Transmission delay Tt : ");       scanf("%lf", &Tt);
    printf("Propagation delay Tp : ");        scanf("%lf", &Tp);
    printf("Processing delay Tproc : ");      scanf("%lf", &Tproc);
    printf("ACK transmission delay Tack : "); scanf("%lf", &Tack);

    if (n < 1 || Tt <= 0) { printf("Wrong input\n"); return 1; }

    printf("\nLoss model\n 1. No loss\n 2. Lose specific packets\n 3. Lose every Nth packet of the window\n 4. Random loss\nChoice : ");
    scanf("%d", &mode);

    if (mode == 2) {
        char line[200];
        printf("Packets to lose (e.g. 3,7) : ");
        scanf(" %199[^\n]", line);
        for (char *t = strtok(line, ", "); t && c.nforced < MAXLOST; t = strtok(NULL, ", "))
            c.forced[c.nforced++] = atoi(t);
    } else if (mode == 3) {
        printf("N : ");
        scanf("%d", &loss_n);
    } else if (mode == 4) {
        printf("Data loss %% : "); scanf("%lf", &dloss);
        printf("ACK loss %%  : "); scanf("%lf", &aloss);
    }

    /* ---------------- formulas ---------------- */
    double a = Tp / Tt;
    int Nmax = (int)(1 + 2 * a + 1e-9);      /* (int) cuts the decimal part = floor */
    if (Nmax < 1) Nmax = 1;

    int k = 1;
    while ((1 << k) < Nmax) k++;          /* smallest k with 2^k >= Nmax */
    M = 1 << k;
    W = (Nmax < M - 1) ? Nmax : M - 1;    /* W = min(Nmax, 2^k - 1) */

    double RTT = Tt + 2 * Tp + Tproc + Tack;
    double timeout = RTT;
    double real_timeout = timeout * SCALE_MS / 1000.0;

    printf("\na = Tp/Tt = %.3f\n", a);
    printf("Nmax = floor(1+2a) = %d\n", Nmax);
    printf("k = %d   (2^k = %d)\n", k, M);
    printf("Window size = min(Nmax, 2^k - 1) = %d\n", W);
    printf("RTT = Tt + 2Tp + Tproc + Tack = %.3f\n", RTT);
    printf("Timeout = RTT = %.3f\n", timeout);
    printf("Real timeout = timeout*100/1000 = %.3f sec\n\n", real_timeout);

    /* ---------------- socket + handshake ---------------- */
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in server;
    memset(&server, 0, sizeof server);
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &server.sin_addr);
    connect(fd, (struct sockaddr *)&server, sizeof server);

    c.n = n; c.mod = M; c.loss_mode = mode; c.loss_n = loss_n;
    c.tt = Tt; c.tp = Tp; c.tproc = Tproc; c.tack = Tack;
    c.data_loss = dloss; c.ack_loss = aloss;

    int connected = 0;
    for (int i = 0; i < 3 && !connected; i++) {
        if (send(fd, &c, sizeof c, 0) < 0) receiver_down();
        fd_set rf; FD_ZERO(&rf); FD_SET(fd, &rf);
        struct timeval tv = {1, 0};
        if (select(fd + 1, &rf, NULL, NULL, &tv) > 0) {
            struct packet p;
            if (recv(fd, &p, sizeof p, 0) < 0) receiver_down();
            if (p.type == CFG_ACK) connected = 1;
        }
    }
    if (!connected) receiver_down();

    /* ---------------- go back n ---------------- */
    double *send_time = calloc(n, sizeof(double));   /* timer start of every packet */
    int *tries = calloc(n, sizeof(int));
    double link_free = 0;                            /* sender is busy sending until this time */

    printf("Time\t\tTransmitted\tOutstanding\tAck\n");
    start = real_now();
    row();

    while (base < n) {
        double now = sim_now();

        /* 1. timeout of the oldest packet -> go back to base */
        if (next > base && now - send_time[base] >= timeout + JITTER) {
            next = base;
            row();
        }

        /* 2. send the next packet if window has space */
        now = sim_now();
        if (next < n && next - base < W && now >= link_free) {
            struct packet p;
            p.type = DATA;
            p.seq = next % M;
            p.id = next;
            p.attempt = ++tries[next];
            p.winpos = next - base + 1;
            if (send(fd, &p, sizeof p, 0) < 0) receiver_down();
            total_sent++;

            send_time[next] = now;          /* start timer */
            link_free = now + Tt;           /* line is busy for Tt */
            next++;
            if (next > high) high = next;
            row();
        }

        /* 3. check for an ACK (waits 1 ms real time at most) */
        fd_set rf; FD_ZERO(&rf); FD_SET(fd, &rf);
        struct timeval tv = {0, 1000};
        if (select(fd + 1, &rf, NULL, NULL, &tv) > 0) {
            struct packet p;
            if (recv(fd, &p, sizeof p, 0) < 0) receiver_down();
            if (p.type == ACK) {
                int delta = (p.seq - base % M + M) % M;   /* how many packets this ACK covers */
                if (delta > 0 && delta <= high - base) {
                    base += delta;
                    if (next < base) next = base;
                }
                row();
            }
        }
    }

    printf("\nTotal packets transmitted : %d\n", total_sent);
    printf("Total time taken          : %.1f\n", sim_now());

    free(send_time);
    free(tries);
    close(fd);
    return 0;
}
