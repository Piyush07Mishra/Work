#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <time.h>

#define PORT 8000

typedef struct {
    int hop_index;
    int frequency;
    char data_chunk;
} FHSSPacket;

int FREQ_TABLE[8] = {200, 300, 400, 500, 600, 700, 800, 900};

int main() {
    int clientSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (clientSock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    struct sockaddr_in servAddr;
    memset(&servAddr, 0, sizeof(servAddr));

    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    servAddr.sin_port = htons(PORT);

    if (connect(clientSock, (struct sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
        perror("Connection failed");
        close(clientSock);
        return 1;
    }

    char message[8];

    printf("Enter message string to transmit via FHSS: ");
    scanf("%7s", message);

    int total_hops = strlen(message);
    int net_hops = htonl(total_hops);

    if (send(clientSock, &net_hops, sizeof(net_hops), 0) != sizeof(net_hops)) {
        perror("Send failed");
        close(clientSock);
        return 1;
    }

    srand(time(NULL));

    printf("\nTransmitting FHSS Packets over Socket...\n");

    for (int i = 0; i < total_hops; i++) {
        int hop_idx = rand() % 8;

        FHSSPacket pkt;
        pkt.hop_index = htonl(hop_idx);
        pkt.frequency = htonl(FREQ_TABLE[hop_idx]);
        pkt.data_chunk = message[i];

        if (send(clientSock, &pkt, sizeof(pkt), 0) != sizeof(pkt)) {
            perror("Send failed");
            close(clientSock);
            return 1;
        }

        printf("Sent Hop %d -> Freq: %d kHz | Data: '%c'\n",
               i + 1, FREQ_TABLE[hop_idx], message[i]);
    }

    close(clientSock);
    return 0;
}