#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_CHIPS 1100

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server, client;

    char spread[MAX_CHIPS];
    char recovered[MAX_CHIPS / 11 + 1];

    int barker[11] = {1,0,1,1,0,1,1,1,0,0,0};

    int i, j;
    int chipCount;
    int bitCount = 0;

    socklen_t client_len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if(server_fd < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    printf("Socket created successfully\n");

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if(bind(server_fd, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        printf("Bind failed\n");
        close(server_fd);
        return 1;
    }

    printf("Bind successful\n");

    listen(server_fd, 5);

    printf("Waiting for client...\n");

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &client_len);

    if(client_fd < 0)
    {
        printf("Accept failed\n");
        close(server_fd);
        return 1;
    }

    printf("Client connected\n");

    memset(spread, 0, sizeof(spread));

    recv(client_fd, spread, sizeof(spread), 0);

    chipCount = strlen(spread);

    printf("\nReceived Spread Data: ");

    for(i = 0; i < chipCount; i++)
    {
        printf("%c", spread[i]);

        if((i + 1) % 11 == 0)
            printf(" ");
    }

    printf("\n");


    for(i = 0; i < chipCount; i = i + 11)
    {
        int result = 0;

        for(j = 0; j < 11; j++)
        {
            int chip = spread[i + j] - '0';

            result = result + (chip ^ barker[j]);
        }


        if(result == 11)
        {
            recovered[bitCount++] = '1';
        }
        else
        {
            recovered[bitCount++] = '0';
        }
    }

    recovered[bitCount] = '\0';

    printf("Recovered Data: %s\n", recovered);

    close(client_fd);
    close(server_fd);

    return 0;
}
