#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>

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

int main(void)
{
    int server_sock, client_sock;
    int expected_seq = 0;
    int first_ack = 1;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    struct sockaddr_in server = {0};

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(server_sock, (struct sockaddr *)&server,
             sizeof(server)) < 0) {
        perror("bind");
        close(server_sock);
        return 1;
    }

    if (listen(server_sock, 1) < 0) {
        perror("listen");
        close(server_sock);
        return 1;
    }

    printf("Receiver waiting on port %d...\n", PORT);

    client_sock = accept(server_sock, NULL, NULL);

    if (client_sock < 0) {
        perror("accept");
        close(server_sock);
        return 1;
    }

    printf("Sender connected.\n");

    while (1) {
        Frame frame;
        ACK ack;

        if (recv_all(client_sock, &frame, sizeof(frame)) < 0) {
            printf("Sender disconnected.\n");
            break;
        }

        printf("\nReceived frame %d, sequence number %d\n",
               frame.n, frame.seq);

        if (frame.seq == expected_seq) {
            printf("New frame accepted.\n");
            expected_seq = 1 - expected_seq;
        } else {
            printf("Duplicate frame detected. Not processing it again.\n");
        }

        ack.ack = frame.seq;

       
        if (first_ack) {
            printf("Simulating loss of the first ACK %d.\n", ack.ack);
            first_ack = 0;
            continue;
        }

        if (send_all(client_sock, &ack, sizeof(ack)) < 0) {
            printf("Failed to send ACK.\n");
            break;
        }

        printf("ACK %d sent.\n", ack.ack);
    }

    close(client_sock);
    close(server_sock);

    return 0;
}