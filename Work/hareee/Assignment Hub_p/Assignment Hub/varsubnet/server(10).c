#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_SUBNETS 20

int main()
{
    int s, c, n, req[MAX_SUBNETS];
    int oct[4], hostBits, offset = 0;
    char ip[50];
    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0)
    {
        perror("Socket");
        return 1;
    }

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(s, (struct sockaddr *)&server, sizeof(server)) < 0 ||
        listen(s, 5) < 0)
    {
        perror("Server");
        close(s);
        return 1;
    }

    printf("Waiting for client...\n");

    c = accept(s, (struct sockaddr *)&client, &len);
    if (c < 0)
    {
        perror("Accept");
        close(s);
        return 1;
    }

    if (recv(c, ip, sizeof(ip), MSG_WAITALL) != sizeof(ip) ||
        recv(c, &n, sizeof(n), MSG_WAITALL) != sizeof(n) ||
        recv(c, req, sizeof(req), MSG_WAITALL) != sizeof(req))
    {
        printf("Receive failed.\n");
        close(c);
        close(s);
        return 1;
    }

    ip[49] = '\0';

    if (sscanf(ip, "%d.%d.%d.%d",
               &oct[0], &oct[1], &oct[2], &oct[3]) != 4 ||
        n < 1 || n > MAX_SUBNETS)
    {
        printf("Invalid input.\n");
        close(c);
        close(s);
        return 1;
    }

    for (int i = 0; i < 4; i++)
    {
        if (oct[i] < 0 || oct[i] > 255)
        {
            printf("Invalid IP address.\n");
            close(c);
            close(s);
            return 1;
        }
    }

    char cls;
    int baseBits;

    if (oct[0] >= 1 && oct[0] <= 126)
    {
        cls = 'A';
        hostBits = 24;
        baseBits = 8;
    }
    else if (oct[0] >= 128 && oct[0] <= 191)
    {
        cls = 'B';
        hostBits = 16;
        baseBits = 16;
    }
    else if (oct[0] >= 192 && oct[0] <= 223)
    {
        cls = 'C';
        hostBits = 8;
        baseBits = 24;
    }
    else
    {
        printf("Only Class A, B and C are supported.\n");
        close(c);
        close(s);
        return 1;
    }

    for (int i = 0; i < n; i++)
    {
        if (req[i] < 1)
        {
            printf("Invalid host requirement.\n");
            close(c);
            close(s);
            return 1;
        }
    }

    for (int i = 0; i < n - 1; i++)
    {
        for (int j = i + 1; j < n; j++)
        {
            if (req[i] < req[j])
            {
                int t = req[i];
                req[i] = req[j];
                req[j] = t;
            }
        }
    }

    printf("\nVLSM SUBNETTING RESULT\n");
    printf("IP Address: %s\n", ip);
    printf("Class: %c\n\n", cls);
    printf("%-8s %-12s %-20s %-20s %-18s\n",
           "Subnet", "Required", "Subnet ID",
           "Broadcast ID", "Subnet Mask");

    for (int i = 0; i < n; i++)
    {
        int size = 1;
        int host = 0;

        while (size < req[i] && size <= (1 << 29))
        {
            size *= 2;
            host++;
        }

        if (host >= hostBits || offset + size > (1 << hostBits))
        {
            printf("Insufficient address space for subnet %d.\n", i + 1);
            break;
        }

        int start = offset;
        int end = start + size - 1;
        int net[4] = {oct[0], oct[1], oct[2], oct[3]};
        int bc[4] = {oct[0], oct[1], oct[2], oct[3]};

        if (cls == 'A')
        {
            net[1] = (start >> 16) & 255;
            net[2] = (start >> 8) & 255;
            net[3] = start & 255;

            bc[1] = (end >> 16) & 255;
            bc[2] = (end >> 8) & 255;
            bc[3] = end & 255;
        }
        else if (cls == 'B')
        {
            net[2] = (start >> 8) & 255;
            net[3] = start & 255;

            bc[2] = (end >> 8) & 255;
            bc[3] = end & 255;
        }
        else
        {
            net[3] = start & 255;
            bc[3] = end & 255;
        }

        int prefix = 32 - host;
        int mask[4] = {0, 0, 0, 0};

        for (int j = 0; j < prefix; j++)
            mask[j / 8] |= 1 << (7 - j % 8);

        printf("%-8d %-12d %d.%d.%d.%d    %d.%d.%d.%d    %d.%d.%d.%d\n",
               i + 1, req[i],
               net[0], net[1], net[2], net[3],
               bc[0], bc[1], bc[2], bc[3],
               mask[0], mask[1], mask[2], mask[3]);

        offset += size;
    }

    close(c);
    close(s);
    return 0;
}