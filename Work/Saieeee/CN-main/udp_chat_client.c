#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>

#define PORT 9000
#define MSG_LEN 1024
#define NAME_LEN 32

int main(int argc, char *argv[]) {
    const char *server_ip = (argc >= 2) ? argv[1] : "127.0.0.1";
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); return 1; }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid server IP address: %s\n", server_ip);
        close(sockfd); return 1;
    }

    char username[NAME_LEN];
    printf("Enter your username (no spaces, max 31 characters): ");
    if (!fgets(username, sizeof(username), stdin)) { close(sockfd); return 1; }
    username[strcspn(username, "\r\n")] = '\0';
    if (username[0] == '\0' || strchr(username, ' ') || strchr(username, '|')) {
        fprintf(stderr, "Invalid username. Use 1-31 characters without spaces or |.\n");
        close(sockfd); return 1;
    }

    char join_msg[NAME_LEN + 8];
    snprintf(join_msg, sizeof(join_msg), "JOIN %s", username);
    if (sendto(sockfd, join_msg, strlen(join_msg), 0,
               (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("sendto"); close(sockfd); return 1;
    }

    printf("\nConnected to UDP chat server %s:%d.\n", server_ip, PORT);
    printf("Commands: /all message | /msg username message | /history | /quit\n\n");
    printf("Message: "); fflush(stdout);

    int running = 1;
    while (running) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(sockfd, &readfds);
        int maxfd = sockfd > STDIN_FILENO ? sockfd : STDIN_FILENO;
        int ready = select(maxfd + 1, &readfds, NULL, NULL, NULL);
        if (ready < 0) { if (errno == EINTR) continue; perror("select"); break; }

        if (FD_ISSET(sockfd, &readfds)) {
            char buffer[MSG_LEN + 256];
            struct sockaddr_in from;
            socklen_t from_len = sizeof(from);
            ssize_t n = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0,
                                 (struct sockaddr *)&from, &from_len);
            if (n < 0) { if (errno == EINTR) continue; perror("recvfrom"); break; }
            buffer[n] = '\0';
            if (strcmp(buffer, "HISTORY_BEGIN") == 0) {
                printf("\n--- Saved chat history ---\n");
            } else if (strcmp(buffer, "HISTORY_END") == 0) {
                printf("--- End of history ---\nMessage: "); fflush(stdout);
            } else if (strncmp(buffer, "HISTORY ", 8) == 0) {
                printf("%s\n", buffer + 8);
            } else if (strcmp(buffer, "OK Welcome to the UDP chat.") == 0) {
                printf("%s\n", buffer);
            } else if (strncmp(buffer, "BYE ", 4) == 0) {
                printf("\n%s\n", buffer + 4); running = 0;
            } else {
                printf("\n%s\nMessage: ", buffer); fflush(stdout);
            }
        }

        if (running && FD_ISSET(STDIN_FILENO, &readfds)) {
            char input[MSG_LEN];
            if (!fgets(input, sizeof(input), stdin)) {
                snprintf(input, sizeof(input), "/quit\n");
            }
            input[strcspn(input, "\r\n")] = '\0';
            if (input[0] == '\0') { printf("Message: "); fflush(stdout); continue; }
            if (strcmp(input, "/quit") == 0) {
                (void)sendto(sockfd, input, strlen(input), 0,
                             (struct sockaddr *)&server_addr, sizeof(server_addr));
                printf("Leaving chat...\n");
                running = 0;
            } else if (strncmp(input, "/all ", 5) == 0 ||
                       strncmp(input, "/msg ", 5) == 0 ||
                       strcmp(input, "/history") == 0) {
                if (sendto(sockfd, input, strlen(input), 0,
                           (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
                    perror("sendto");
            } else {
                printf("Use /all message or /msg username message.\n");
            }
            if (running) { printf("Message: "); fflush(stdout); }
        }
    }

    close(sockfd);
    return 0;
}
