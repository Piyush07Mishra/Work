#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int server_fd, client_fd;

    char data[200];
    char stuffed[400];

    int i = 0;
    int k = 0;
    int count = 0;

    char flag[] = "01111110";

    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8082);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));

    listen(server_fd, 5);

    printf("Bit Stuffing Server waiting...\n");

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &len);

    recv(client_fd, data, sizeof(data), 0);

    for (int j = 0; j < 8; j++)
    {
        stuffed[k++] = flag[j];
    }

    while (data[i] != '\0')
    {
        stuffed[k++] = data[i];

        if (data[i] == '1')
        {
            count++;

            if (count == 5)
            {
                stuffed[k++] = '0';
                count = 0;
            }
        }
        else
        {
            count = 0;
        }

        i++;
    }

    for (int j = 0; j < 8; j++)
    {
        stuffed[k++] = flag[j];
    }

    stuffed[k] = '\0';

    send(client_fd, stuffed, k + 1, 0);

    printf("Bit stuffing completed.\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
