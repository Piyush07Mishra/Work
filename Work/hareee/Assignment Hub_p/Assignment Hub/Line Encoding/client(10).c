#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 8080

int main()
{
    int sockfd;
    int choice;
    int n;
    float V;
    char bits[200];
    char output[5000];

    struct sockaddr_in server;
    socklen_t server_len = sizeof(server);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("Enter data bits: ");
    scanf("%s", bits);

    printf("Enter voltage: ");
    scanf("%f", &V);

    printf("\nChoose encoding scheme:\n");
    printf("1. Unipolar RZ\n");
    printf("2. NRZ-L\n");
    printf("3. NRZ-I\n");
    printf("4. Manchester\n");
    printf("5. Differential Manchester\n");
    printf("6. AMI\n");
    printf("7. Pseudoternary\n");
    printf("Enter your choice: ");
    scanf("%d", &choice);

    //data
    sendto(sockfd, bits, strlen(bits) + 1, 0,
           (struct sockaddr *)&server, sizeof(server));

    //voltage
    sendto(sockfd, &V, sizeof(V), 0,
           (struct sockaddr *)&server, sizeof(server));

    //choice
    sendto(sockfd, &choice, sizeof(choice), 0,
           (struct sockaddr *)&server, sizeof(server));

    printf("\nData sent successfully to the server\n");
    printf("Waiting for output from server\n");

    n = recvfrom(sockfd, output, sizeof(output) - 1, 0,
                 (struct sockaddr *)&server, &server_len);

    if (n > 0)
    {
        output[n] = '\0';

        printf("Encoded Output: %s\n", output);
    }
    else
    {
        printf("Failed to receive encoded output.\n");
    }

    close(sockfd);

    return 0;
}
