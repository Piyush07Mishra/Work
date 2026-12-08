#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int sock;
    struct sockaddr_in server;

    int packets, loss_every;
    int packet, ack;

    float TT, TP, RTT;
    float current_time = 0.0;

    printf("Enter Transmission Time (TT) in seconds: ");
    scanf("%f", &TT);

    printf("Enter Propagation Time (TP) in seconds: ");
    scanf("%f", &TP);

    printf("Enter RTT in milliseconds: ");
    scanf("%f", &RTT);

    printf("Enter Number of Packets: ");
    scanf("%d", &packets);

    printf("Enter loss pattern ");
    scanf("%d", &loss_every);

    /*
       For this assignment simulation:
       RTT value 10 is treated as 10 time units.
       Therefore 3 RTT = 30.
    */

    printf("\nSTOP AND WAIT ARQ\n");

    printf("TT = %.2f sec\n", TT);
    printf("TP = %.2f sec\n", TP);
    printf("RTT = %.0f ms\n", RTT);
    printf("Timeout = 3 RTT = %.2f sec\n", 3 * RTT);

    /*
       Create socket
    */

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock,
                (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        perror("Connection failed");
        return 1;
    }

    /*
       Stop-and-Wait ARQ
    */

    for (packet = 1; packet <= packets; packet++)
    {
        float start;
        float transmission_end;
        float packet_received;
        float ack_sent;
        float ack_received;

        start = current_time;

        transmission_end = start + TT;

        printf("\nPacket %d sent at       : %.2f\n",
               packet, start);

        printf("Transmission ends at   : %.2f\n",
               transmission_end);

        /*
           Every nth packet is lost
        */

        if (packet % loss_every == 0)
        {
            printf("Packet %d LOST\n", packet);

            /*
               Wait for 3 RTT
            */

            current_time =
                transmission_end + (3 * RTT);

            printf("3 RTT timeout at       : %.2f\n",
                   current_time);

            /*
               Retransmission
            */

            printf("Retransmitting Packet %d at %.2f\n",
                   packet, current_time);

            /*
               Send retransmitted packet
            */

            send(sock,
                 &packet,
                 sizeof(packet),
                 0);

            /*
               Required assignment timing:
               Retransmission -> TP -> Receiver
            */

            packet_received =
                current_time + TP;

            ack_sent =
                packet_received + TT;

            ack_received =
                ack_sent + TP;

            recv(sock,
                 &ack,
                 sizeof(ack),
                 0);

            printf("Packet %d received at   : %.2f\n",
                   packet, packet_received);

            printf("ACK %d sent at          : %.2f\n",
                   packet, ack_sent);

            printf("ACK %d received at      : %.2f\n",
                   packet, ack_received);

            current_time = ack_received;
        }

        /*
           Normal packet
        */

        else
        {
            send(sock,
                 &packet,
                 sizeof(packet),
                 0);

            packet_received =
                transmission_end + TP;

            ack_sent =
                packet_received + TT;

            ack_received =
                ack_sent + TP;

            recv(sock,
                 &ack,
                 sizeof(ack),
                 0);

            printf("Packet %d received at   : %.2f\n",
                   packet, packet_received);

            printf("ACK %d sent at          : %.2f\n",
                   packet, ack_sent);

            printf("ACK %d received at      : %.2f\n",
                   packet, ack_received);

            current_time = ack_received;
        }
    }

    printf("\nTOTAL TIME = %.2f seconds\n",
           current_time);

    close(sock);

    return 0;
}
