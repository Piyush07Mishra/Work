#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 8192

int main(void)
{
    int sockfd;
    struct sockaddr_in server_addr;
    char ip[50];
    char buffer[BUFFER_SIZE];
    int bytes;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("========== IPv4 CLASS ANALYSIS CLIENT ==========\n");
    printf("Enter IPv4 address: ");
    if (scanf("%49s", ip) != 1) {
        printf("Input error.\n");
        close(sockfd);
        return 1;
    }

    if (sendto(sockfd, ip, strlen(ip) + 1, 0,
               (struct sockaddr *)&server_addr,
               sizeof(server_addr)) < 0) {
        perror("Sending IP failed");
        close(sockfd);
        return 1;
    }

    printf("\nIP address sent to server. Waiting for result...\n\n");

    bytes = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, NULL, NULL);
    if (bytes < 0) {
        perror("Receiving result failed");
        close(sockfd);
        return 1;
    }

    buffer[bytes] = '\0';
    printf("%s\n", buffer);

    close(sockfd);
    return 0;
}
