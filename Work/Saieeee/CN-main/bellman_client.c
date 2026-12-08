#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define SERVER_IP "127.0.0.1"
#define PORT 8080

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
        perror("connect (start the server first)");
        close(sockfd);
        return 1;
    }

    printf("Connected to Bellman-Ford server at %s:%d.\n", SERVER_IP, PORT);
    printf("Enter the inputs when prompted by the server.\n\n");
    fflush(stdout);

    for (;;) {
        fd_set readfds;
        int maxfd;

        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(sockfd, &readfds);
        maxfd = (sockfd > STDIN_FILENO) ? sockfd : STDIN_FILENO;

        int ready = select(maxfd + 1, &readfds, NULL, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            perror("select");
            break;
        }

        /* Forward keyboard input to the server without stdio buffering. */
        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            ssize_t nread = read(STDIN_FILENO, buffer, sizeof(buffer));
            if (nread <= 0) {
                shutdown(sockfd, SHUT_WR);
                FD_CLR(STDIN_FILENO, &readfds);
            } else {
                ssize_t sent = 0;
                while (sent < nread) {
                    ssize_t n = write(sockfd, buffer + sent, (size_t)(nread - sent));
                    if (n < 0) {
                        if (errno == EINTR)
                            continue;
                        perror("write to server");
                        close(sockfd);
                        return 1;
                    }
                    sent += n;
                }
            }
        }

        /* Forward server output to this terminal. */
        if (FD_ISSET(sockfd, &readfds)) {
            ssize_t nread = read(sockfd, buffer, sizeof(buffer));
            if (nread <= 0)
                break;

            ssize_t written = 0;
            while (written < nread) {
                ssize_t n = write(STDOUT_FILENO, buffer + written,
                                  (size_t)(nread - written));
                if (n < 0) {
                    if (errno == EINTR)
                        continue;
                    perror("write to terminal");
                    close(sockfd);
                    return 1;
                }
                written += n;
            }
        }
    }

    close(sockfd);
    return 0;
}

