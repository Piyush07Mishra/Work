#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int sock;
    int total_packets;
    int lost_count, lost[20];
    int packet, lost_flag, ack;
    int i, j;

    float TT, TP;
    float current_time = 0.0;
    float sent_time, received_time;
    float ack_sent_time, ack_received_time;
    float timeout_time;

    int total_transmissions;

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr *)&server,
            sizeof(server));

    printf("Connected to server.\n");

    printf("Enter Transmission Time (TT): ");
    scanf("%f", &TT);

    printf("Enter Propagation Time (TP): ");
    scanf("%f", &TP);

    printf("Enter total packets: ");
    scanf("%d", &total_packets);

    printf("Enter number of lost packets: ");
    scanf("%d", &lost_count);

    if(lost_count > 0)
    {
        printf("Enter lost packet numbers: ");

        for(i = 0; i < lost_count; i++)
            scanf("%d", &lost[i]);
    }

    for(i = 1; i <= total_packets; i++)
    {
        lost_flag = 0;

        for(j = 0; j < lost_count; j++)
        {
            if(i == lost[j])
            {
                lost_flag = 1;
                break;
            }
        }

        packet = i;

        sent_time = current_time;
        received_time = sent_time + TT + TP;
        ack_sent_time = received_time + TT;
        ack_received_time = ack_sent_time + TP;

        printf("\nPacket %d sent at       : %.2f",
               packet, sent_time);

        printf("\nPacket %d received at   : %.2f",
               packet, received_time);

        send(sock, &packet, sizeof(packet), 0);
        send(sock, &lost_flag, sizeof(lost_flag), 0);

        recv(sock, &ack, sizeof(ack), 0);

        if(ack == -1)
        {
            printf("\nPacket %d lost", packet);

            printf("\nTimer started at       : %.2f",
                   sent_time);

            timeout_time = ack_received_time;

            printf("\nTimer expired at       : %.2f",
                   timeout_time);

            current_time = timeout_time;
        }
        else
        {
            printf("\nACK %d sent at          : %.2f",
                   ack, ack_sent_time);

            printf("\nACK %d received at      : %.2f",
                   ack, ack_received_time);

            current_time = ack_received_time;
        }
    }

    for(i = 0; i < lost_count; i++)
    {
        packet = lost[i];

        lost_flag = 0;

        sent_time = current_time;
        received_time = sent_time + TT + TP;
        ack_sent_time = received_time + TT;
        ack_received_time = ack_sent_time + TP;

        printf("\nRetransmitting Packet %d", packet);

        printf("\nPacket %d sent at       : %.2f",
               packet, sent_time);

        printf("\nPacket %d received at   : %.2f",
               packet, received_time);

        send(sock, &packet, sizeof(packet), 0);
        send(sock, &lost_flag, sizeof(lost_flag), 0);

        recv(sock, &ack, sizeof(ack), 0);

        printf("\nACK %d sent at          : %.2f",
               ack, ack_sent_time);

        printf("\nACK %d received at      : %.2f",
               ack, ack_received_time);

        current_time = ack_received_time;
    }

    total_transmissions = total_packets + lost_count;

    printf("\n\nTotal Transmissions = %d",
           total_transmissions);

    printf("\nTotal Time = %.2f\n",
           current_time);

    packet = -1;

    send(sock, &packet, sizeof(packet), 0);

    close(sock);

    return 0;
}
