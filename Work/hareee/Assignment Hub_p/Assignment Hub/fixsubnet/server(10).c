#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main()
{
    int s, c, n, a, b, d, bits, host, borrowed = 0;
    int total = 1, prefix, size, mask[4];
    char ip[50], result[16000];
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
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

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

    if (recv(c, ip, sizeof(ip), MSG_WAITALL) <= 0 ||
        recv(c, &n, sizeof(n), MSG_WAITALL) != sizeof(n))
    {
        printf("Receive failed.\n");
        close(c);
        close(s);
        return 1;
    }

    ip[49] = '\0';

    if (sscanf(ip, "%d.%d.%d.%d", &a, &b, &bits, &d) != 4 ||
        a < 1 || a > 223 || a == 127 ||
        b < 0 || b > 255 || bits < 0 || bits > 255 ||
        d < 0 || d > 255 || n < 1)
    {
        snprintf(result, sizeof(result), "Invalid input.");
        send(c, result, strlen(result) + 1, 0);
        close(c);
        close(s);
        return 0;
    }

    int oct[4];
    sscanf(ip, "%d.%d.%d.%d", &oct[0], &oct[1], &oct[2], &oct[3]);

    int classBits;
    char cls;

    if (oct[0] <= 126)
    {
        cls = 'A';
        classBits = 8;
        host = 24;
    }
    else if (oct[0] <= 191)
    {
        cls = 'B';
        classBits = 16;
        host = 16;
    }
    else if (oct[0] <= 223)
    {
        cls = 'C';
        classBits = 24;
        host = 8;
    }
    else
    {
        snprintf(result, sizeof(result), "Only Class A, B and C are supported.");
        send(c, result, strlen(result) + 1, 0);
        close(c);
        close(s);
        return 0;
    }

    while (total < n)
    {
        total *= 2;
        borrowed++;
    }

    if (borrowed >= host)
    {
        snprintf(result, sizeof(result), "Too many subnets requested.");
        send(c, result, strlen(result) + 1, 0);
        close(c);
        close(s);
        return 0;
    }

    prefix = classBits + borrowed;
    size = 1 << (host - borrowed);

    for (int i = 0; i < 4; i++)
        mask[i] = 0;

    for (int i = 0; i < prefix; i++)
        mask[i / 8] |= 1 << (7 - i % 8);

    int used = snprintf(result, sizeof(result),
        "SUBNETTING RESULT\nIP Address: %s\nClass: %c\nRequested subnets: %d\nAvailable subnets: %d\nBorrowed bits: %d\nPrefix: /%d\nSubnet mask: %d.%d.%d.%d\nAddresses per subnet: %d\n\nSubnet\tNetwork ID\t\tBroadcast ID\n",
        ip, cls, n, total, borrowed, prefix,
        mask[0], mask[1], mask[2], mask[3], size);

    for (int i = 0; i < total && used < (int)sizeof(result) - 100; i++)
    {
        int v = i * size;
        int w = v + size - 1;
        int na[4] = {oct[0], oct[1], oct[2], oct[3]};
        int ba[4] = {oct[0], oct[1], oct[2], oct[3]};

        if (cls == 'A')
        {
            na[1] = (v >> 16) & 255;
            na[2] = (v >> 8) & 255;
            na[3] = v & 255;
            ba[1] = (w >> 16) & 255;
            ba[2] = (w >> 8) & 255;
            ba[3] = w & 255;
        }
        else if (cls == 'B')
        {
            na[2] = (v >> 8) & 255;
            na[3] = v & 255;
            ba[2] = (w >> 8) & 255;
            ba[3] = w & 255;
        }
        else
        {
            na[3] = v & 255;
            ba[3] = w & 255;
        }

        used += snprintf(result + used, sizeof(result) - used,
            "%d\t%d.%d.%d.%d\t%d.%d.%d.%d\n",
            i + 1, na[0], na[1], na[2], na[3],
            ba[0], ba[1], ba[2], ba[3]);
    }

    send(c, result, strlen(result) + 1, 0);

    printf("Subnetting result sent.\n");

    close(c);
    close(s);
    return 0;
}