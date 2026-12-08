#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <time.h>

int main()
{
    int clientFD = socket(AF_INET, SOCK_STREAM, 0);

    if (clientFD == -1)
    {
        perror("socket");
        return 1;
    }

    struct sockaddr_in serverAddress = {0};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(5000);

    inet_pton(AF_INET, "127.0.0.1", &serverAddress.sin_addr);

    if (connect(clientFD, (struct sockaddr *)&serverAddress,
                sizeof(serverAddress)) == -1)
    {
        perror("connect");
        close(clientFD);
        return 1;
    }

    int count;

    printf("Enter number of frames (1-1000): ");

    if (scanf("%d", &count) != 1 || count < 1 || count > 1000)
    {
        printf("Invalid number of frames.\n");
        close(clientFD);
        return 1;
    }

    if (send(clientFD, &count, sizeof(count), 0) != sizeof(count))
    {
        printf("Failed to send frame count.\n");
        close(clientFD);
        return 1;
    }

    printf("\nStarting transmission...\n\n");
    
    printf("%-12s %-15s %-12s\n",
           "Frame No.", "Sent", "ACK Received");
    

    clock_t start = clock();

    int completed = 0;

    for (int i = 1; i <= count; i++)
    {
        char frame[100];
        snprintf(frame, sizeof(frame), "FRAME %d", i);

        if (send(clientFD, frame, strlen(frame) + 1, 0) <= 0)
        {
            printf("Failed to send frame %d.\n", i);
            break;
        }

        char ack[100] = {0};

        if (recv(clientFD, ack, sizeof(ack) - 1, 0) <= 0)
        {
            printf("Failed to receive ACK for frame %d.\n", i);
            break;
        }

        printf("%-12d %-15s %-12s\n", i, frame, ack);
        completed++;
    }

    double totalTime = (double)(clock() - start) / CLOCKS_PER_SEC;

    
    printf("Frames requested : %d\n", count);
    printf("Frames completed  : %d\n", completed);
    printf("ACKs received : %d\n", completed);
    printf("Total  time  : %.6f seconds\n", totalTime);

    

    if (completed == count)
        printf("Status: Transmission completed successfully.\n");
    else
        printf("Status: Transmission incomplete.\n");

    close(clientFD);

    return 0;
}