#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>
#include <netinet/in.h>

#define PORT 8080

int main(void) {
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[4096];

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) { perror("socket"); return 1; }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        fprintf(stderr, "Make sure dijkstra_server is running first.\n");
        close(sockfd);
        return 1;
    }

    printf("Connected to Dijkstra server.\n");
    printf("Enter input when the server prompts you.\n\n");

    while (1) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(sockfd, &readfds);

        int maxfd = sockfd > STDIN_FILENO ? sockfd : STDIN_FILENO;
        int ready = select(maxfd + 1, &readfds, NULL, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR) continue;
            perror("select"); break;
        }

        if (FD_ISSET(sockfd, &readfds)) {
            ssize_t n = read(sockfd, buffer, sizeof(buffer));
            if (n <= 0) {
                if (n < 0) perror("read from server");
                break;
            }
            ssize_t sent = 0;
            while (sent < n) {
                ssize_t w = write(STDOUT_FILENO, buffer + sent, (size_t)(n - sent));
                if (w <= 0) { perror("write to terminal"); close(sockfd); return 1; }
                sent += w;
            }
        }

        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            ssize_t n = read(STDIN_FILENO, buffer, sizeof(buffer));
            if (n <= 0) {
                shutdown(sockfd, SHUT_WR);
                break;
            }
            ssize_t sent = 0;
            while (sent < n) {
                ssize_t w = write(sockfd, buffer + sent, (size_t)(n - sent));
                if (w <= 0) { perror("write to server"); close(sockfd); return 1; }
                sent += w;
            }
        }
    }

    close(sockfd);
    return 0;
}

