#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_BITS 100

int main()
{
    int sock;
    struct sockaddr_in server;

    char data[MAX_BITS];
    char spread[MAX_BITS * 11 + 1];

    int barker[11] = {1,0,1,1,0,1,1,1,0,0,0};

    int i, j;
    int bitCount;
    int k = 0;

    /* Create socket */
    sock = socket(AF_INET, SOCK_STREAM, 0);

    if(sock < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

    /* Server address */
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    /* Connect to server */
    if(connect(sock, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        printf("Connection failed\n");
        close(sock);
        return 1;
    }

    printf("Connected to server\n");

    /* Input binary data */
    printf("Enter binary data: ");
    scanf("%99s", data);

    bitCount = strlen(data);

    /* DSSS SPREADING */

    for(i = 0; i < bitCount; i++)
    {
        int bit = data[i] - '0';

        for(j = 0; j < 11; j++)
        {
            spread[k++] = (bit ^ barker[j]) + '0';
        }
    }

    spread[k] = '\0';

    printf("\nOriginal Data : %s\n", data);

    printf("Spread Data   : ");

    for(i = 0; i < k; i++)
    {
        printf("%c", spread[i]);

        if((i + 1) % 11 == 0)
            printf(" ");
    }

    printf("\n");

    /* Send spread data */
    send(sock, spread, strlen(spread) + 1, 0);

    printf("Spread data sent to server\n");

    close(sock);

    return 0;
}
