/* Go-Back-N  -  RECEIVER
 * compile : gcc receiver.c -o receiver
 * run     : ./receiver      (start this before ./sender)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>

#define PORT      8080
#define SCALE_MS  100           /* 1 simulated second = 100 ms real time */
#define MAXLOST   50
#define QSIZE     1000

#define CFG      1
#define CFG_ACK  2
#define DATA     3
#define ACK      4

struct config {
    int type;
    int n, mod, loss_mode, loss_n, nforced, forced[MAXLOST];
    double tt, tp, tproc, tack, data_loss, ack_loss;
};

struct packet {
    int type, seq, id, attempt, winpos;
};

int fd;
struct sockaddr_in sender;
socklen_t slen = sizeof sender;
struct config c;
int active = 0;
int expected = 0;               /* next sequence number we want */

/* ACKs waiting for their time to be sent */
double due[QSIZE];
int ackno[QSIZE], lose[QSIZE];
int head = 0, tail = 0, count = 0;

double real_now() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

/* p is a percentage */
int chance(double p) {
    return (rand() % 10000) < p * 100;
}

int in_list(int id) {
    for (int i = 0; i < c.nforced; i++)
        if (c.forced[i] == id) return 1;
    return 0;
}

void got_data(struct packet *p) {
    int lost = 0;

    if (c.loss_mode == 2) lost = (p->attempt == 1 && in_list(p->id + 1));
    if (c.loss_mode == 3) lost = (c.loss_n > 0 && p->winpos % c.loss_n == 0);
    if (c.loss_mode == 4) lost = chance(c.data_loss);

    if (lost) {
        printf("P%d lost\n", p->id + 1);
        return;
    }

    if (p->seq == expected) {
        expected = (expected + 1) % c.mod;
        printf("P%d accepted\n", p->id + 1);
    } else {
        printf("P%d discarded\n", p->id + 1);
    }

    /* the sender sends at the start of Tt, so the ACK is back after
       Tt + Tp + Tproc + Tack + Tp = RTT  (simulated seconds) */
    double rtt = c.tt + c.tp + c.tproc + c.tack + c.tp;

    due[tail]   = real_now() + rtt * SCALE_MS / 1000.0;
    ackno[tail] = expected;               /* cumulative ACK = next expected */
    lose[tail]  = (c.loss_mode == 4) ? chance(c.ack_loss) : 0;
    tail = (tail + 1) % QSIZE;
    count++;
}

void send_due_acks() {
    while (count > 0 && due[head] <= real_now()) {
        if (lose[head]) {
            printf("ACK %d lost\n", ackno[head]);
        } else {
            struct packet a = {ACK, ackno[head], 0, 0, 0};
            sendto(fd, &a, sizeof a, 0, (struct sockaddr *)&sender, slen);
        }
        head = (head + 1) % QSIZE;
        count--;
    }
}

int main() {
    srand(time(NULL));
    setbuf(stdout, NULL);

    fd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in me;
    memset(&me, 0, sizeof me);
    me.sin_family = AF_INET;
    me.sin_port = htons(PORT);
    me.sin_addr.s_addr = INADDR_ANY;

    int on = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    if (bind(fd, (struct sockaddr *)&me, sizeof me) < 0) {
        perror("bind");
        return 1;
    }
    printf("Receiver waiting on port %d\n", PORT);

    while (1) {
        /* sleep until a packet comes or the first ACK is due */
        struct timeval tv, *ptv = NULL;
        if (count > 0) {
            double w = due[head] - real_now();
            if (w < 0) w = 0;
            tv.tv_sec = (int)w;
            tv.tv_usec = (int)((w - (int)w) * 1000000);
            ptv = &tv;
        }

        fd_set rf; FD_ZERO(&rf); FD_SET(fd, &rf);
        if (select(fd + 1, &rf, NULL, NULL, ptv) > 0) {
            char buf[1024];
            int r = recvfrom(fd, buf, sizeof buf, 0, (struct sockaddr *)&sender, &slen);
            int type = *(int *)buf;

            if (r > 0 && type == CFG) {              /* new run from the sender */
                memcpy(&c, buf, sizeof c);
                expected = 0;
                head = tail = count = 0;
                active = 1;
                printf("\nNew run: n=%d, mod=%d, loss model=%d\n", c.n, c.mod, c.loss_mode);
                struct packet ok = {CFG_ACK, 0, 0, 0, 0};
                sendto(fd, &ok, sizeof ok, 0, (struct sockaddr *)&sender, slen);
            } else if (r > 0 && type == DATA && active) {
                got_data((struct packet *)buf);
            }
        }
        send_due_acks();
    }
}
