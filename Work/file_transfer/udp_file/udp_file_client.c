
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdint.h>

#define PORT 8081
#define CHUNK 1000
#define PACKET_SIZE 1006

int main()
{
    int sock;
    struct sockaddr_in server, client;
    socklen_t clientLen = sizeof(client);

    char packet[PACKET_SIZE];
    char filename[100], outputName[120];
    char metadata[200];
    FILE *fp;

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket");
        return 1;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (struct sockaddr *)&server,
             sizeof(server)) < 0) {
        perror("Bind");
        close(sock);
        return 1;
    }

    printf("UDP Receiver waiting for sender...\n");

    // Receive filename and file size
    int n = recvfrom(sock, metadata, sizeof(metadata) - 1, 0,
                     (struct sockaddr *)&client, &clientLen);

    if (n <= 0) {
        printf("Metadata not received.\n");
        close(sock);
        return 1;
    }

    metadata[n] = '\0';

    unsigned long long fileSize;
    if (sscanf(metadata, "%99s %llu", filename, &fileSize) != 2 ||
        strchr(filename, '/') || strchr(filename, '\\')) {
        printf("Invalid file information.\n");
        close(sock);
        return 1;
    }

    snprintf(outputName, sizeof(outputName),
             "received_%s", filename);

    fp = fopen(outputName, "wb");
    if (!fp) {
        perror("File creation");
        close(sock);
        return 1;
    }

    // Acknowledge metadata
    sendto(sock, "OK", 2, 0,
           (struct sockaddr *)&client, clientLen);

    printf("Receiving: %s\n", filename);
    printf("File size: %llu bytes\n", fileSize);

    unsigned int expectedSeq = 0;
    unsigned long long received = 0;

    while (received < fileSize) {

        n = recvfrom(sock, packet, sizeof(packet), 0,
                     (struct sockaddr *)&client, &clientLen);

        if (n < 6) continue;

        uint32_t netSeq;
        uint16_t netLen;

        memcpy(&netSeq, packet, 4);
        memcpy(&netLen, packet + 4, 2);

        unsigned int seq = ntohl(netSeq);
        unsigned int dataLen = ntohs(netLen);

        if (dataLen > CHUNK || n != 6 + (int)dataLen)
            continue;

        // Write only the expected packet.
        if (seq == expectedSeq &&
            received + dataLen <= fileSize) {

            if (fwrite(packet + 6, 1, dataLen, fp) != dataLen) {
                perror("File writing");
                fclose(fp);
                close(sock);
                return 1;
            }

            received += dataLen;
            expectedSeq++;

            printf("Received packet %u (%u bytes)\n",
                   seq, dataLen);
        }

        // ACK both new and duplicate packets.
        // A duplicate is acknowledged again but not written twice.
        uint32_t ack = htonl(seq);

        sendto(sock, &ack, sizeof(ack), 0,
               (struct sockaddr *)&client, clientLen);
    }

    fclose(fp);

    printf("\nUDP file received successfully: %s\n", outputName);
    printf("Total bytes received: %llu\n", received);

    close(sock);
    return 0;
}
