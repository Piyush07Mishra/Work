#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int sock;
    int packets, window;
    int lost_count, lost[100];
    int i, j, k;
    int packet, ack;
    int total_transmissions = 0;

    float TT, TP;
    float current_time = 0.0;

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr *)&server, sizeof(server));

    printf("Connected to server.\n");

    printf("Enter Transmission Time (TT): ");
    scanf("%f", &TT);

    printf("Enter Propagation Time (TP): ");
    scanf("%f", &TP);

    printf("Enter total packets: ");
    scanf("%d", &packets);

    printf("Enter window size: ");
    scanf("%d", &window);

    printf("Enter number of lost packets: ");
    scanf("%d", &lost_count);

    if (lost_count > 0)
    {
        printf("Enter lost packets: ");

        for (i = 0; i < lost_count; i++)
            scanf("%d", &lost[i]);
    }

    send(sock, &window, sizeof(window), 0);

    printf("\nSLIDING WINDOW / GO-BACK-N\n");
    printf("TT = %.2f\n", TT);
    printf("TP = %.2f\n", TP);
    printf("Window Size = %d\n", window);

    for (i = 1; i <= packets; i += window)
    {
        int start = i;
        int end = i + window - 1;

        if (end > packets)
            end = packets;

        printf("\nWindow: %d to %d\n", start, end);

        for (j = start; j <= end; j++)
        {
            float sent_time;
            float transmission_end;
            float packet_received;
            float ack_sent;
            float ack_received;

            int is_lost = 0;

            for (k = 0; k < lost_count; k++)
            {
                if (lost[k] == j)
                {
                    is_lost = 1;
                    break;
                }
            }

            packet = j;

            sent_time = current_time;
            transmission_end = sent_time + TT;
            packet_received = transmission_end + TP;
            ack_sent = packet_received + TT;
            ack_received = ack_sent + TP;

            printf("\nPacket %d sent at       : %.2f\n",
                   packet, sent_time);

            printf("Packet %d received at   : %.2f\n",
                   packet, packet_received);

            total_transmissions++;

            send(sock, &packet, sizeof(packet), 0);
            send(sock, &is_lost, sizeof(is_lost), 0);

            recv(sock, &ack, sizeof(ack), 0);

            if (ack == -1)
            {
                printf("Packet %d LOST\n", packet);

                printf("Timer started at       : %.2f\n",
                       sent_time);

                printf("Timer expired at       : %.2f\n",
                       ack_received);

                printf("\nGo-Back-N Retransmission\n");

                current_time = ack_received;

                for (k = j; k <= end; k++)
                {
                    float r_sent;
                    float r_end;
                    float r_received;
                    float r_ack_sent;
                    float r_ack_received;

                    int no_error = 0;

                    packet = k;

                    r_sent = current_time;
                    r_end = r_sent + TT;
                    r_received = r_end + TP;
                    r_ack_sent = r_received + TT;
                    r_ack_received = r_ack_sent + TP;

                    printf("\nPacket %d retransmitted at : %.2f\n",
                           packet, r_sent);

                    printf("Packet %d received at      : %.2f\n",
                           packet, r_received);

                    total_transmissions++;

                    send(sock,
                         &packet,
                         sizeof(packet),
                         0);

                    send(sock,
                         &no_error,
                         sizeof(no_error),
                         0);

                    recv(sock,
                         &ack,
                         sizeof(ack),
                         0);

                    printf("ACK %d sent at             : %.2f\n",
                           ack, r_ack_sent);

                    printf("ACK %d received at         : %.2f\n",
                           ack, r_ack_received);

                    current_time = r_ack_received;
                }

                break;
            }
            else
            {
                printf("ACK %d sent at          : %.2f\n",
                       ack, ack_sent);

                printf("ACK %d received at      : %.2f\n",
                       ack, ack_received);

                current_time = ack_received;
            }
        }
    }

    packet = -1;

    send(sock,
         &packet,
         sizeof(packet),
         0);

    printf("\nTotal Transmissions = %d\n",
           total_transmissions);

    printf("Total Time = %.2f\n",
           current_time);

    printf("All packets transmitted successfully.\n");

    close(sock);

    return 0;
}
