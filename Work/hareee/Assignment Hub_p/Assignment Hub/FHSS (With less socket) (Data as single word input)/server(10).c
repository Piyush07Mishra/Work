#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8000

typedef struct {
    int hop_index;
    int frequency;
    char data_chunk;
} FHSSPacket;

int main() {
    int servSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (servSock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    int opt = 1;
    setsockopt(servSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));

    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servAddr.sin_port = htons(PORT);

    if (bind(servSock, (struct sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
        perror("Bind failed");
        close(servSock);
        return 1;
    }

    if (listen(servSock, 5) < 0) {
        perror("Listen failed");
        close(servSock);
        return 1;
    }

    printf("FHSS Server listening on port %d...\n", PORT);

    struct sockaddr_in clntAddr;
    socklen_t clntLen = sizeof(clntAddr);

    int clntSock = accept(servSock, (struct sockaddr *)&clntAddr, &clntLen);

    if (clntSock < 0) {
        perror("Accept failed");
        close(servSock);
        return 1;
    }

    int total_hops;

    if (recv(clntSock, &total_hops, sizeof(total_hops), MSG_WAITALL) != sizeof(total_hops)) {
        printf("Failed to receive hop count.\n");
        close(clntSock);
        close(servSock);
        return 1;
    }

    total_hops = ntohl(total_hops);

    printf("\n--- FHSS Signal Received at Server ---\n");
    printf("Hop # | Hop Index | Received Freq | Data Character\n");
    printf("-------------------------------------------------\n");

    FHSSPacket packet;

    for (int i = 0; i < total_hops; i++) {
        if (recv(clntSock, &packet, sizeof(packet), MSG_WAITALL) != sizeof(packet)) {
            printf("Failed to receive packet.\n");
            close(clntSock);
            close(servSock);
            return 1;
        }

        printf("  %2d  |     %d     |    %d kHz    |      '%c'\n",
               i + 1,
               ntohl(packet.hop_index),
               ntohl(packet.frequency),
               packet.data_chunk);
    }

    close(clntSock);
    close(servSock);

    return 0;
}