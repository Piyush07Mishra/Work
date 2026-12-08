#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 8192

int main()
{
    int sockfd;
    struct sockaddr_in server_addr;

    char ip[50];
    char buffer[BUFFER_SIZE];


    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    
    printf("IPv4 ADDRESS ANALYSIS - CLIENT\n");
    


    printf("\nEnter IPv4 address: ");
    scanf("%49s", ip);

    sendto(sockfd,
           ip,
           strlen(ip) + 1,
           0,
           (struct sockaddr *)&server_addr,
           sizeof(server_addr));

    printf("\nIP address sent to server.\n");
    printf("Waiting for result...\n\n");

    {
        struct sockaddr_in from_addr;
        socklen_t from_len = sizeof(from_addr);

        int bytes;

        bytes = recvfrom(sockfd,
                         buffer,
                         sizeof(buffer) - 1,
                         0,
                         (struct sockaddr *)&from_addr,
                         &from_len);

        if (bytes < 0)
        {
            perror("Receiving result failed");
            close(sockfd);
            return 1;
        }

        buffer[bytes] = '\0';
    }

    printf("IPv4 ADDRESS ANALYSIS\n");

    printf("%s", buffer);

    
    printf("END OF ANALYSIS\n");
    
  
    close(sockfd);

    return 0;
}
