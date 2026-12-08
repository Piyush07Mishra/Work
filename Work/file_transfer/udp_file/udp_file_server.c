
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <stdint.h>

#define PORT 8081
#define CHUNK 1000
#define PACKET_SIZE 1006
#define MAX_RETRIES 10

int main()
{
    int sock, choice;
    struct sockaddr_in server;
    socklen_t serverLen = sizeof(server);

    char ip[50], filename[100];
    char buffer[CHUNK];
    char packet[PACKET_SIZE];
    char metadata[200];
    char response[20];

    FILE *fp;

    printf("Enter Receiver IP address: ");
    scanf("%49s", ip);

    printf("\nSelect file type:\n");
    printf("1. Script file (script.py)\n");
    printf("2. Text file (text.txt)\n");
    printf("3. Audio file (audio.mp3)\n");
    printf("4. Video file (video.mp4)\n");
    printf("Enter choice: ");
    scanf("%d", &choice);

    switch (choice) {
        case 1: strcpy(filename, "script.py"); break;
        case 2: strcpy(filename, "text.txt"); break;
        case 3: strcpy(filename, "audio.mp3"); break;
        case 4: strcpy(filename, "video.mp4"); break;
        default:
            printf("Invalid choice.\n");
            return 1;
    }

    fp = fopen(filename, "rb");
    if (!fp) {
        perror("File opening");
        return 1;
    }

    fseek(fp, 0, SEEK_END);
    long fileSize = ftell(fp);
    rewind(fp);

    if (fileSize < 0) {
        printf("Unable to determine file size.\n");
        fclose(fp);
        return 1;
    }

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Socket");
        fclose(fp);
        return 1;
    }

    // Set 1-second ACK timeout
    struct timeval timeout;
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if (inet_pton(AF_INET, ip, &server.sin_addr) != 1) {
        printf("Invalid IP address.\n");
        fclose(fp);
        close(sock);
        return 1;
    }

    // Send metadata and wait for receiver acknowledgement
    snprintf(metadata, sizeof(metadata), "%s %ld",
             filename, fileSize);

    int metadataAck = 0;

    for (int retry = 0; retry < MAX_RETRIES; retry++) {

        sendto(sock, metadata, strlen(metadata), 0,
               (struct sockaddr *)&server, serverLen);

        int n = recvfrom(sock, response, sizeof(response), 0,
                         NULL, NULL);

        if (n == 2 && memcmp(response, "OK", 2) == 0) {
            metadataAck = 1;
            break;
        }

        printf("Metadata ACK timeout. Retrying...\n");
    }

    if (!metadataAck) {
        printf("Receiver did not acknowledge metadata.\n");
        fclose(fp);
        close(sock);
        return 1;
    }

    printf("\nStarting UDP file transfer...\n");

    unsigned int seq = 0;
    size_t n;

    while ((n = fread(buffer, 1, CHUNK, fp)) > 0) {

        uint32_t netSeq = htonl(seq);
        uint16_t netLen = htons((uint16_t)n);

        memcpy(packet, &netSeq, 4);
        memcpy(packet + 4, &netLen, 2);
        memcpy(packet + 6, buffer, n);

        int acknowledged = 0;

        for (int retry = 0; retry < MAX_RETRIES; retry++) {

            sendto(sock, packet, 6 + n, 0,
                   (struct sockaddr *)&server, serverLen);

            uint32_t ack;
            int bytes = recvfrom(sock, &ack, sizeof(ack), 0,
                                 NULL, NULL);

            if (bytes == sizeof(ack) && ntohl(ack) == seq) {
                acknowledged = 1;
                break;
            }

            printf("Packet %u ACK timeout. Retrying...\n", seq);
        }

        if (!acknowledged) {
            printf("Transfer failed at packet %u.\n", seq);
            fclose(fp);
            close(sock);
            return 1;
        }

        printf("Packet %u sent successfully (%zu bytes)\n",
               seq, n);

        seq++;
    }

    if (ferror(fp)) {
        perror("File reading");
    } else {
        printf("\nFile sent successfully: %s\n", filename);
        printf("Total packets sent: %u\n", seq);
        printf("File size: %ld bytes\n", fileSize);
    }

    fclose(fp);
    close(sock);

    return 0;
}
