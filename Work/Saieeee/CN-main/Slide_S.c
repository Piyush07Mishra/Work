#include <stdio.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int server_sock;
    int client_sock;

    struct sockaddr_in server;
    struct sockaddr_in client;

    socklen_t client_len = sizeof(client);

    float TT, TP, A;

    int max_packets;
    int n;
    int sequence_numbers;
    int window_size;
    int remaining;
    int final_time;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    if (server_sock < 0)
    {
        printf("Socket creation failed.\n");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_sock,
             (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        printf("Bind failed.\n");
        close(server_sock);
        return 1;
    }

    listen(server_sock, 5);

    printf("Server waiting...\n");

    client_sock = accept(server_sock,
                         (struct sockaddr *)&client,
                         &client_len);

    if (client_sock < 0)
    {
        printf("Accept failed.\n");
        close(server_sock);
        return 1;
    }

    printf("Client connected.\n");

    recv(client_sock, &TT, sizeof(TT), 0);
    recv(client_sock, &TP, sizeof(TP), 0);
    recv(client_sock, &A, sizeof(A), 0);

    recv(client_sock,
         &max_packets,
         sizeof(max_packets), 0);

    recv(client_sock,
         &n,
         sizeof(n), 0);

    recv(client_sock,
         &sequence_numbers,
         sizeof(sequence_numbers), 0);

    recv(client_sock,
         &window_size,
         sizeof(window_size), 0);

    recv(client_sock,
         &remaining,
         sizeof(remaining), 0);

    recv(client_sock,
         &final_time,
         sizeof(final_time), 0);

    printf("\nTT = %.2f\n", TT);
    printf("TP = %.2f\n", TP);
    printf("A = %.2f\n", A);

    printf("Maximum Packets = %d\n",
           max_packets);

    printf("Number of Bits = %d\n",
           n);

    printf("Sequence Numbers = ");

    for (int i = 0; i < sequence_numbers; i++)
        printf("%d ", i);

    printf("\nWindow Size = %d\n",
           window_size);

    printf("Remaining Packets = %d\n",
           remaining);

    printf("Total Time = T%d\n",
           final_time);

    close(client_sock);
    close(server_sock);

    return 0;
}
