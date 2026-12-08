#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>

#define PORT 8080
#define SERVER_IP "127.0.0.1"

int main(void) {
    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[4096];

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid server IP address.\n");
        close(sockfd);
        return 1;
    }

    if (connect(sockfd, (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0) {
        perror("connect (make sure the server is running)");
        close(sockfd);
        return 1;
    }

    fprintf(stderr, "Connected to subnet server at %s:%d\n",
            SERVER_IP, PORT);

    /* Relay terminal input to the server and server output to the terminal. */
    for (;;) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(sockfd, &readfds);

        int maxfd = (sockfd > STDIN_FILENO) ? sockfd : STDIN_FILENO;
        int ready = select(maxfd + 1, &readfds, NULL, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            perror("select");
            break;
        }

        if (FD_ISSET(sockfd, &readfds)) {
            ssize_t n = read(sockfd, buffer, sizeof(buffer));
            if (n <= 0)
                break;

            ssize_t written = 0;
            while (written < n) {
                ssize_t w = write(STDOUT_FILENO, buffer + written,
                                  (size_t)(n - written));
                if (w < 0) {
                    if (errno == EINTR)
                        continue;
                    perror("write stdout");
                    close(sockfd);
                    return 1;
                }
                written += w;
            }
        }

        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            ssize_t n = read(STDIN_FILENO, buffer, sizeof(buffer));
            if (n <= 0) {
                shutdown(sockfd, SHUT_WR);
                /* Keep receiving any remaining server output. */
                FD_CLR(STDIN_FILENO, &readfds);
                /* Terminal EOF usually means the session is over. */
                break;
            }

            ssize_t sent = 0;
            while (sent < n) {
                ssize_t w = write(sockfd, buffer + sent, (size_t)(n - sent));
                if (w < 0) {
                    if (errno == EINTR)
                        continue;
                    perror("write socket");
                    close(sockfd);
                    return 1;
                }
                sent += w;
            }
        }
    }

    close(sockfd);
    return 0;
}

