#include <stdio.h>
#include <math.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int sock;
    struct sockaddr_in server;

    float TT, TP, A;

    int max_packets;
    int n;
    int sequence_numbers;
    int window_size;
    int remaining;

    int first_ack_time;
    int time;

    printf("Enter Transmission Time (TT): ");
    scanf("%f", &TT);

    printf("Enter Propagation Time (TP): ");
    scanf("%f", &TP);

    if (TT <= 0 || TP < 0)
    {
        printf("Invalid input.\n");
        return 1;
    }

    A = TP / TT;

    max_packets = (int)floor(1 + 2 * A);

    n = (int)floor(log2(max_packets));

    sequence_numbers = (int)pow(2, n);

    window_size = sequence_numbers;

    if (window_size > max_packets)
        window_size = max_packets;

    remaining = max_packets - window_size;

    first_ack_time = (int)floor(2 * TT + 2 * TP);

    printf("\nA = %.2f\n", A);
    printf("Maximum Packets = %d\n", max_packets);
    printf("Number of Bits = %d\n", n);

    printf("Sequence Numbers = ");

    for (int i = 0; i < sequence_numbers; i++)
        printf("%d ", i);

    printf("\nWindow Size = %d\n", window_size);
    printf("Remaining Packets = %d\n", remaining);

    printf("\nT\tT\t\tA\tO\n");

    for (int i = 0; i < window_size; i++)
    {
        printf("T%d\t%d(C1)\t\t-\t%d\n",
               i,
               i,
               max_packets - i);
    }

    for (int i = 0; i < remaining; i++)
    {
        int packet = window_size + i;
        int seq = packet % sequence_numbers;

        printf("T%d\t%d(C2)\t\t-\t%d\n",
               packet,
               seq,
               remaining - i);
    }

    for (int i = 0; i < window_size; i++)
    {
        int ack = i;

        time = first_ack_time + i;

        int outstanding = remaining;

        if (i < remaining)
            outstanding = remaining - i;

        if (i == 0)
        {
            printf("T%d\t-\t\tACK %d\t%d\n",
                   time,
                   ack,
                   outstanding);
        }
        else
        {
            printf("T%d\t-\t\tACK %d\t%d\n",
                   time,
                   ack,
                   outstanding);
        }
    }

    for (int i = 0; i < remaining; i++)
    {
        int packet = window_size + i;
        int seq = packet % sequence_numbers;

        time = first_ack_time + window_size + 2 + i;

        printf("T%d\t%d(C2)\t\tACK %d\t%d\n",
               time,
               seq,
               seq,
               remaining - i - 1);
    }

    int final_time;

    if (remaining > 0)
    {
        final_time =
            first_ack_time +
            window_size +
            2 +
            remaining - 1;
    }
    else
    {
        final_time =
            first_ack_time +
            window_size - 1;
    }

    printf("\nTotal Time = T%d\n", final_time);

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        printf("Socket creation failed.\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock,
                (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        printf("Server connection failed.\n");
        close(sock);
        return 1;
    }

    send(sock, &TT, sizeof(TT), 0);
    send(sock, &TP, sizeof(TP), 0);
    send(sock, &A, sizeof(A), 0);
    send(sock, &max_packets, sizeof(max_packets), 0);
    send(sock, &n, sizeof(n), 0);
    send(sock, &sequence_numbers,
         sizeof(sequence_numbers), 0);
    send(sock, &window_size,
         sizeof(window_size), 0);
    send(sock, &remaining,
         sizeof(remaining), 0);
    send(sock, &final_time,
         sizeof(final_time), 0);

    close(sock);

    return 0;
}
