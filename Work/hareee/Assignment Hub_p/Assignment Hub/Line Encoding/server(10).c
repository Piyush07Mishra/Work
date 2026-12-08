#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 8080

int main()
{
    int sockfd;
    int choice;
    int n, data_len, voltage_len, choice_len;
    int i;
    float V;
    float level;
    char bits[200];
    char output[5000];
    char response[100];
    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(sockfd, (struct sockaddr *)&server, sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(sockfd);
        return 1;
    }

    printf("UDP Server waiting...\n");

    //receiving data
    data_len = recvfrom(sockfd, bits, sizeof(bits) - 1, 0,
                        (struct sockaddr *)&client, &client_len);

    if (data_len <= 0)
    {
        printf("Error receiving data bits\n");
        close(sockfd);
        return 1;
    }

    bits[data_len] = '\0';

    //voltage receive
    voltage_len = recvfrom(sockfd, &V, sizeof(V), 0,
                           (struct sockaddr *)&client, &client_len);

    if (voltage_len != sizeof(V))
    {
        printf("Error receiving voltage\n");
        close(sockfd);
        return 1;
    }

    //choice receive
    choice_len = recvfrom(sockfd, &choice, sizeof(choice), 0,
                          (struct sockaddr *)&client, &client_len);

    if (choice_len != sizeof(choice))
    {
        printf("Error receiving choice\n");
        close(sockfd);
        return 1;
    }

    n = strlen(bits);

    if (n == 0 || V <= 0)
    {
        strcpy(response, "Invalid input");
        sendto(sockfd, response, strlen(response) + 1, 0,
               (struct sockaddr *)&client, client_len);
        close(sockfd);
        return 1;
    }

    for (i = 0; i < n; i++)
    {
        if (bits[i] != '0' && bits[i] != '1')
        {
            strcpy(response, "Invalid binary data");
            sendto(sockfd, response, strlen(response) + 1, 0,
                   (struct sockaddr *)&client, client_len);
            close(sockfd);
            return 1;
        }
    }

    output[0] = '\0';


    switch (choice)
    {
        case 1:
            strcat(output, "Unipolar RZ: ");

            for (i = 0; i < n; i++)
            {
                if (bits[i] == '1')
                    sprintf(output + strlen(output), "%.1f 0 | ", V);
                else
                    strcat(output, "0 0 | ");
            }
            break;

        case 2:
            strcat(output, "NRZ-L: ");

            for (i = 0; i < n; i++)
            {
                if (bits[i] == '0')
                    sprintf(output + strlen(output), "%.1f %.1f | ", V, V);
                else
                    sprintf(output + strlen(output), "-%.1f -%.1f | ", V, V);
            }
            break;

        case 3:
            strcat(output, "NRZ-I: ");
            level = V;

            for (i = 0; i < n; i++)
            {
                if (bits[i] == '1')
                    level = -level;

                sprintf(output + strlen(output), "%.1f %.1f | ", level, level);
            }
            break;

        case 4:
            strcat(output, "Manchester: ");

            for (i = 0; i < n; i++)
            {
                if (bits[i] == '1')
                    sprintf(output + strlen(output), "-%.1f %.1f | ", V, V);
                else
                    sprintf(output + strlen(output), "%.1f -%.1f | ", V, V);
            }
            break;

        case 5:
            strcat(output, "Differential Manchester: ");
            level = -V;

            for (i = 0; i < n; i++)
            {
                if (bits[i] == '0')
                    level = -level;

                sprintf(output + strlen(output), "%.1f ", level);

                level = -level;

                sprintf(output + strlen(output), "%.1f | ", level);
            }
            break;

        case 6:
            strcat(output, "AMI: ");
            level = V;

            for (i = 0; i < n; i++)
            {
                if (bits[i] == '1')
                {
                    sprintf(output + strlen(output), "%.1f %.1f | ", level, level);
                    level = -level;
                }
                else
                {
                    strcat(output, "0 0 | ");
                }
            }
            break;

        case 7:
            strcat(output, "Pseudoternary: ");
            level = V;

            for (i = 0; i < n; i++)
            {
                if (bits[i] == '0')
                {
                    sprintf(output + strlen(output), "%.1f %.1f | ", level, level);
                    level = -level;
                }
                else
                {
                    strcat(output, "0 0 | ");
                }
            }
            break;

        default:
            strcpy(output, "Invalid encoding choice");
            break;
    }

    //output send
    sendto(sockfd, output, strlen(output) + 1, 0,
           (struct sockaddr *)&client, client_len);

    printf("Encoded output sent to client.\n");

    close(sockfd);

    return 0;
}
