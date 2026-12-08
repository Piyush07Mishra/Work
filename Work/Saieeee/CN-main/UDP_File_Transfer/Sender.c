
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

#define PORT 8080
#define CHUNK_SIZE 1024
#define MAX_RETRIES 10
#define FILENAME_SIZE 128

struct Packet
{
    uint32_t seq;
    uint16_t len;
    uint8_t last;
    uint8_t type;
    char filename[FILENAME_SIZE];
    char data[CHUNK_SIZE];
};

struct ACK
{
    uint32_t seq;
};

int getFileType(char *filename)
{
    char *ext = strrchr(filename, '.');

    if (ext == NULL)
        return 0;

    if (!strcasecmp(ext, ".c") ||
        !strcasecmp(ext, ".py") ||
        !strcasecmp(ext, ".sh"))
        return 1;

    if (!strcasecmp(ext, ".txt"))
        return 2;

    if (!strcasecmp(ext, ".mp3") ||
        !strcasecmp(ext, ".wav"))
        return 3;

    if (!strcasecmp(ext, ".mp4") ||
        !strcasecmp(ext, ".avi"))
        return 4;

    return 0;
}

const char *typeName(int type)
{
    switch (type)
    {
        case 1: return "Script";
        case 2: return "Text";
        case 3: return "Audio";
        case 4: return "Video";
        default: return "Unknown";
    }
}

int main(int argc, char *argv[])
{
    int sock, retries, type;
    FILE *fp;
    struct sockaddr_in server;
    struct timeval timeout = {1, 0};

    struct Packet packet;
    struct ACK ack;

    char *filename;
    char *base;
    uint32_t seq = 0;
    size_t bytes;

    if (argc != 3)
    {
        printf("Usage: %s <receiver_ip> <filename>\n", argv[0]);
        return 1;
    }

    filename = argv[2];

    base = strrchr(filename, '/');
    base = (base == NULL) ? filename : base + 1;

    if (strlen(base) >= FILENAME_SIZE)
    {
        printf("Filename is too long.\n");
        return 1;
    }

    type = getFileType(base);

    if (type == 0)
    {
        printf("Unsupported file type.\n");
        printf("Supported: .c, .py, .sh, .txt, .mp3, .wav, .mp4, .avi\n");
        return 1;
    }

    fp = fopen(filename, "rb");

    if (fp == NULL)
    {
        perror("File opening failed");
        return 1;
    }

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        fclose(fp);
        return 1;
    }

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if (inet_pton(AF_INET, argv[1], &server.sin_addr) != 1)
    {
        printf("Invalid receiver IP address.\n");
        close(sock);
        fclose(fp);
        return 1;
    }

    printf("\n========== UDP FILE SENDER ==========\n");
    printf("File name : %s\n", base);
    printf("File type : %s\n", typeName(type));
    printf("Receiver  : %s\n", argv[1]);

    while (1)
    {
        memset(&packet, 0, sizeof(packet));

        packet.seq = htonl(seq);
        packet.type = type;

        strcpy(packet.filename, base);

        bytes = fread(packet.data, 1, CHUNK_SIZE, fp);

        if (ferror(fp))
        {
            perror("File reading failed");
            break;
        }

        packet.len = htons((uint16_t)bytes);
        packet.last = (bytes < CHUNK_SIZE);

        int acknowledged = 0;

        for (retries = 0; retries < MAX_RETRIES; retries++)
        {
            if (sendto(sock, &packet, sizeof(packet), 0,
                       (struct sockaddr *)&server,
                       sizeof(server)) < 0)
            {
                perror("Sending failed");
                break;
            }

            printf("Sent packet %u (%zu bytes)\n", seq, bytes);

            socklen_t server_len = sizeof(server);

            if (recvfrom(sock, &ack, sizeof(ack), 0,
                         (struct sockaddr *)&server,
                         &server_len) == sizeof(ack))
            {
                if (ntohl(ack.seq) == seq)
                {
                    printf("ACK received for packet %u\n", seq);
                    acknowledged = 1;
                    break;
                }
            }

            printf("Timeout! Retransmitting packet %u...\n", seq);
        }

        if (!acknowledged)
        {
            printf("Transfer failed: maximum retries reached.\n");
            fclose(fp);
            close(sock);
            return 1;
        }

        if (packet.last)
            break;

        seq++;
    }

    printf("\nFile transferred successfully!\n");

    fclose(fp);
    close(sock);

    return 0;
}
