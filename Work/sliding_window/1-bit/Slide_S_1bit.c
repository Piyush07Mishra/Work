/* Slide_S_1bit.c
   Server/receiver for 1-Bit Sliding Window (Stop-and-Wait ARQ).
   Assumptions:
   - No frame or ACK loss in this basic simulation.
   - ACK transmission and processing time are negligible.
   - Sender starts the timer when it starts transmitting a frame.
   - RTO is derived as TT + 2*TP, so the ACK returns at the RTO
     boundary. At an equal timestamp, a received ACK is processed
     before declaring a timeout.
   - Sender and receiver windows are both size 1.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 29082

typedef struct {
    double tt;
    double tp;
    int frames;
} SimulationInput;

static int recv_all(int fd, void *buffer, size_t length) {
    char *p = (char *)buffer;
    size_t received = 0;
    while (received < length) {
        ssize_t n = recv(fd, p + received, length - received, 0);
        if (n <= 0) return -1;
        received += (size_t)n;
    }
    return 0;
}

int main(void) {
    int server_fd, client_fd, opt = 1;
    struct sockaddr_in address, client_address;
    socklen_t client_len = sizeof(client_address);
    SimulationInput input;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("Receiver/server waiting on port %d...\n", PORT);
    client_fd = accept(server_fd, (struct sockaddr *)&client_address, &client_len);
    if (client_fd < 0) {
        perror("accept");
        close(server_fd);
        return 1;
    }

    if (recv_all(client_fd, &input, sizeof(input)) < 0) {
        printf("Failed to receive simulation inputs.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    close(client_fd);
    close(server_fd);

    if (input.tt <= 0 || input.tp < 0 || input.frames <= 0 ||
        input.frames > 10000) {
        printf("Invalid simulation inputs received.\n");
        return 1;
    }

    const double TT = input.tt;
    const double TP = input.tp;
    const int N = input.frames;
    const double RTT = 2.0 * TP;
    const double RTO = TT + RTT;
    const double receiver_delay = TT + TP;
    const double total_time = N * RTO;

    int *transmitted = calloc((size_t)N, sizeof(int));
    int *acknowledged = calloc((size_t)N, sizeof(int));
    int *outstanding = calloc((size_t)N, sizeof(int));
    if (!transmitted || !acknowledged || !outstanding) {
        printf("Memory allocation failed.\n");
        free(transmitted);
        free(acknowledged);
        free(outstanding);
        return 1;
    }

    printf("\n========== SIMULATION PARAMETERS ==========\n");
    printf("Transmission Time (TT)       = %.2f ms\n", TT);
    printf("One-way Propagation Time (TP)= %.2f ms\n", TP);
    printf("Round Trip Propagation (2TP) = %.2f ms\n", RTT);
    printf("ACK return time from send start = TT + 2TP = %.2f ms\n", RTO);
    printf("Retransmission Timeout (RTO) = %.2f ms (assumed)\n", RTO);
    printf("Sender Window Size           = 1\n");
    printf("Receiver Window Size         = 1\n");
    printf("Sequence numbers             = 0 and 1 (1 bit)\n");
    printf("Number of frames             = %d\n", N);
    printf("============================================\n");

    /*
       Sender window:
       Frame i starts at i*RTO. Its ACK returns at (i+1)*RTO.
       At ACK time, outstanding becomes 0 and acknowledged becomes 1.
       Sequence number alternates 0,1,0,1...
    */
    printf("\n=============== SENDER WINDOW ===============\n");
    printf("Time\tFrame\tSeq\tTimer\t\tTransmitted[]\tAcknowledged[]\tOutstanding[]\n");
    printf("--------------------------------------------------------------------------------\n");

    for (int i = 0; i < N; i++) {
        double send_start = i * RTO;
        double tx_finish = send_start + TT;
        double ack_arrival = send_start + RTO;
        int seq = i % 2;

        transmitted[i] = 1;
        outstanding[i] = 1;

        printf("%.2f\tSEND\t%d\tSTART -> %.2f\t", send_start, seq, ack_arrival);
        for (int j = 0; j < N; j++) printf("%d", transmitted[j]);
        printf("\t\t");
        for (int j = 0; j < N; j++) printf("%d", acknowledged[j]);
        printf("\t\t");
        for (int j = 0; j < N; j++) printf("%d", outstanding[j]);
        printf("\n");

        printf("%.2f\tTX END\t%d\tRunning\t\t", tx_finish, seq);
        for (int j = 0; j < N; j++) printf("%d", transmitted[j]);
        printf("\t\t");
        for (int j = 0; j < N; j++) printf("%d", acknowledged[j]);
        printf("\t\t");
        for (int j = 0; j < N; j++) printf("%d", outstanding[j]);
        printf("\n");

        acknowledged[i] = 1;
        outstanding[i] = 0;

        printf("%.2f\tACK RX\t%d\tSTOPPED\t\t", ack_arrival, seq);
        for (int j = 0; j < N; j++) printf("%d", transmitted[j]);
        printf("\t\t");
        for (int j = 0; j < N; j++) printf("%d", acknowledged[j]);
        printf("\t\t");
        for (int j = 0; j < N; j++) printf("%d", outstanding[j]);
        printf("\n");
    }

    /*
       Receiver timeline:
       Data frame reaches receiver after TT + TP from sender's start.
       Receiver accepts expected alternating bit, delivers frame, and
       immediately sends ACK. ACK reaches sender after another TP.
       Receiver itself has no retransmission timer in Stop-and-Wait.
    */
    printf("\n============== RECEIVER WINDOW ==============\n");
    printf("Time\tEvent\tFrame\tSeq\tExpected\tAction\t\tACK\n");
    printf("---------------------------------------------------------------------\n");

    int expected = 0;
    for (int i = 0; i < N; i++) {
        double send_start = i * RTO;
        double frame_arrival = send_start + receiver_delay;
        int seq = i % 2;

        if (seq == expected) {
            printf("%.2f\tRECV\t%d\t%d\t%d\t\tAccept\t\tACK %d\n",
                   frame_arrival, i + 1, seq, expected, seq);
            expected = 1 - expected;
        } else {
            printf("%.2f\tRECV\t%d\t%d\t%d\t\tDuplicate\tACK %d\n",
                   frame_arrival, i + 1, seq, expected, 1 - expected);
        }
    }

    printf("\n=============== FINAL RESULT ===============\n");
    printf("All %d frames transmitted and acknowledged.\n", N);
    printf("Total time = N * (TT + 2*TP)\n");
    printf("           = %d * (%.2f + 2*%.2f)\n", N, TT, TP);
    printf("           = %.2f ms\n", total_time);
    printf("Note: No packet loss was simulated; hence no actual retransmission occurred.\n");
    printf("RTO is an educational assumption derived from TT and TP, not a measured TCP RTO.\n");

    free(transmitted);
    free(acknowledged);
    free(outstanding);
    return 0;
}
