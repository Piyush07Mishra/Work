#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int sock;
    struct sockaddr_in server;

    int packets;
    int packet;
    
    float TT, TP;
    float current_time = 0;

    // Create socket
    sock = socket(AF_INET, SOCK_STREAM, 0);

    // Server configuration
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    // Connect
    connect(sock,
            (struct sockaddr *)&server,
            sizeof(server));

    // User inputs
    printf("Enter Transmission Time (TT): ");
    scanf("%f", &TT);

    printf("Enter Propagation Time (TP): ");
    scanf("%f", &TP);

    printf("Enter Number of Packets: ");
    scanf("%d", &packets);

    printf("\n--- STOP AND WAIT ---\n\n");

    for (packet = 1; packet <= packets; packet++)
    {
        float start;
        float transmission_end;
        float packet_received;
        float ack_end;
        float ack_received;

        // -----------------------------
        // Packet transmission
        // -----------------------------

        start = current_time;

        transmission_end = start + TT;

        // Packet reaches receiver
        packet_received = transmission_end + TP;

        // -----------------------------
        // Send packet to server
        // -----------------------------

        send(sock,
             &packet,
             sizeof(packet),
             0);

        printf("Packet %d sent at       : %.2f\n",
               packet, start);

        printf("Packet %d received at   : %.2f\n",
               packet, packet_received);

        // -----------------------------
        // Wait for ACK
        // -----------------------------

        recv(sock,
             &packet,
             sizeof(packet),
             0);

        // ACK transmission
        ack_end = packet_received + TT;

        // ACK reaches sender
        ack_received = ack_end + TP;

        printf("ACK %d sent at          : %.2f\n",
               packet, ack_end);

        printf("ACK %d received at      : %.2f\n\n",
               packet, ack_received);

        // Next packet starts after ACK
        current_time = ack_received;
    }

    printf("--------------------------------\n");
    printf("Total Final Time = %.2f\n",
           current_time);

    close(sock);

    return 0;
}
