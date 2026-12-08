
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

int main(void)
{
    int sock;
    int expected = 0;
    int file_open = 0;
    int finished = 0;

    FILE *fp = NULL;

    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);

    struct Packet packet;
    struct ACK ack;

    char output_name[150];

    printf("========== UDP FILE RECEIVER ==========\n");

    /* STEP 1: CREATE UDP SOCKET */

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    /* STEP 2: BIND SOCKET */

    if (bind(sock, (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    printf("Server listening on UDP port %d...\n", PORT);
    printf("Waiting for file...\n");

    /* STEP 3: RECEIVE PACKETS */

    while (!finished)
    {
        ssize_t n;

        memset(&packet, 0, sizeof(packet));

        n = recvfrom(sock, &packet, sizeof(packet), 0,
                     (struct sockaddr *)&client, &client_len);

        if (n < 0)
        {
            perror("Receiving failed");
            break;
        }

        if (n != sizeof(packet))
        {
            printf("Invalid packet size. Ignoring packet.\n");
            continue;
        }

        uint32_t seq = ntohl(packet.seq);
        uint16_t len = ntohs(packet.len);

        if (len > CHUNK_SIZE || packet.last > 1 ||
            packet.type < 1 || packet.type > 4 ||
            memchr(packet.filename, '\0',
                   sizeof(packet.filename)) == NULL)
        {
            printf("Invalid packet received.\n");
            continue;
        }

        /* STEP 4: OPEN OUTPUT FILE */

        if (!file_open)
        {
            if (seq != 0 || packet.filename[0] == '\0' ||
                strchr(packet.filename, '/') != NULL ||
                strchr(packet.filename, '\\') != NULL)
            {
                printf("Invalid first packet.\n");
                continue;
            }

            snprintf(output_name, sizeof(output_name),
                     "received_%s", packet.filename);

            fp = fopen(output_name, "wb");

            if (fp == NULL)
            {
                perror("File creation failed");
                break;
            }

            file_open = 1;

            printf("\nClient connected.\n");
            printf("File name : %s\n", packet.filename);
            printf("File type : %s\n", typeName(packet.type));
            printf("Receiving file...\n");
        }

        /* STEP 5: CHECK SEQUENCE NUMBER */

        if (seq < (uint32_t)expected)
        {
            /* Duplicate packet: acknowledge without rewriting */
            ack.seq = htonl(seq);

            sendto(sock, &ack, sizeof(ack), 0,
                   (struct sockaddr *)&client, client_len);

            printf("Duplicate packet %u. ACK resent.\n", seq);
            continue;
        }

        if (seq > (uint32_t)expected)
        {
            printf("Unexpected packet %u. Expected %d.\n",
                   seq, expected);

            continue;
        }

        /* STEP 6: WRITE DATA */

        if (fwrite(packet.data, 1, len, fp) != len)
        {
            perror("File writing failed");
            break;
        }

        printf("Received packet %u (%u bytes)\n", seq, len);

        expected++;

        /* STEP 7: SEND ACK */

        ack.seq = htonl(seq);

        if (sendto(sock, &ack, sizeof(ack), 0,
                   (struct sockaddr *)&client,
                   client_len) < 0)
        {
            perror("ACK sending failed");
            break;
        }

        printf("ACK sent for packet %u\n", seq);

        /* STEP 8: CHECK END OF FILE */

        if (packet.last)
        {
            fclose(fp);
            fp = NULL;

            finished = 1;

            printf("\nFile received successfully!\n");
            printf("Saved as: %s\n", output_name);
        }
    }

    /*
       Keep receiver alive briefly after the final ACK.
       This allows it to acknowledge a retransmitted final
       packet if the original final ACK was lost.
    */

    if (finished)
    {
        struct timeval timeout = {12, 0};

        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout));

        while (1)
        {
            ssize_t n;

            memset(&packet, 0, sizeof(packet));

            n = recvfrom(sock, &packet, sizeof(packet), 0,
                         (struct sockaddr *)&client, &client_len);

            if (n < 0)
                break;

            if (n == sizeof(packet) &&
                ntohl(packet.seq) == (uint32_t)(expected - 1) &&
                packet.last == 1)
            {
                ack.seq = packet.seq;

                sendto(sock, &ack, sizeof(ack), 0,
                       (struct sockaddr *)&client, client_len);

                printf("Final ACK resent.\n");
            }
        }
    }

    if (fp != NULL)
        fclose(fp);

    close(sock);

    printf("\nReceiver terminated.\n");

    return finished ? 0 : 1;
}
