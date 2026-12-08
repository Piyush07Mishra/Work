
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/time.h>

double start_time;

double getTime()
{
    struct timeval t;
    gettimeofday(&t, NULL);
    return (t.tv_sec + t.tv_usec / 1000000.0) - start_time;
}

int main()
{
    int sock;
    struct sockaddr_in receiver, transmitter;

    int packet;
    int total_packets, window_size;
    int tt, tp, loss;

    int expected = 1;
    int counter = 0;

    int lost[100000] = {0};

    struct timeval start;
    gettimeofday(&start, NULL);
    start_time = start.tv_sec + start.tv_usec / 1000000.0;

    socklen_t len = sizeof(transmitter);

    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(9000);
    receiver.sin_addr.s_addr = INADDR_ANY;

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    if (bind(sock, (struct sockaddr *)&receiver,
             sizeof(receiver)) < 0)
    {
        perror("Bind failed");
        close(sock);
        return 1;
    }

    recvfrom(sock, &total_packets, sizeof(total_packets),
             0, (struct sockaddr *)&transmitter, &len);

    recvfrom(sock, &window_size, sizeof(window_size),
             0, (struct sockaddr *)&transmitter, &len);

    recvfrom(sock, &tt, sizeof(tt),
             0, (struct sockaddr *)&transmitter, &len);

    recvfrom(sock, &tp, sizeof(tp),
             0, (struct sockaddr *)&transmitter, &len);

    recvfrom(sock, &loss, sizeof(loss),
             0, (struct sockaddr *)&transmitter, &len);

    printf("Receiver Started (Go-Back-N)\n");

    printf("Expecting %d packets, Window Size = %d\n\n",
           total_packets, window_size);

    while (expected <= total_packets)
    {
        int result = recvfrom(sock, &packet, sizeof(packet),
                              0, (struct sockaddr *)&transmitter,
                              &len);

        if (result <= 0)
            continue;

        printf("[Time: %.2f] Packet %d arrived at Receiver\n",
               getTime(), packet);

        if (packet == expected)
        {
            if (lost[packet] == 0)
            {
                counter++;

                if (counter == loss)
                {
                    lost[packet] = 1;

                    printf("[Time: %.2f] Packet %d LOST "
                           "(simulated)\n\n",
                           getTime(), packet);

                    continue;
                }

                printf("[Time: %.2f] Packet %d received "
                       "successfully\n",
                       getTime(), packet);

                sendto(sock, &packet, sizeof(packet), 0,
                       (struct sockaddr *)&transmitter, len);

                printf("[Time: %.2f] ACK %d sent\n\n",
                       getTime(), packet);

                expected++;
            }
            else
            {
                printf("[Time: %.2f] Packet %d received "
                       "after retransmission\n",
                       getTime(), packet);

                sendto(sock, &packet, sizeof(packet), 0,
                       (struct sockaddr *)&transmitter, len);

                printf("[Time: %.2f] ACK %d sent\n\n",
                       getTime(), packet);

                expected++;
                counter = 1;
            }
        }
        else
        {
            printf("[Time: %.2f] Packet %d discarded. "
                   "Expected Packet %d\n\n",
                   getTime(), packet, expected);
        }
    }

    printf("All packets received successfully.\n");

    printf("Total elapsed time at Receiver: %.2f seconds\n",
           getTime());

    close(sock);
    return 0;
}
