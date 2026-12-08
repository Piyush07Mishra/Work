#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 8080

/* Original subnet calculator logic preserved in this function. */
int runSubnetCalculator(void) {
    int a, b, c, d, prefix;
    int mask[4];
    int first[4], last[4];
    int i, remaining;

    printf("Enter IP address with prefix: ");

    if (scanf("%d.%d.%d.%d/%d",
              &a, &b, &c, &d, &prefix) != 5) {
        printf("Invalid IP address format!\n");
        return 1;
    }

    if (a < 0 || a > 255 || b < 0 || b > 255 ||
        c < 0 || c > 255 || d < 0 || d > 255 ||
        prefix < 0 || prefix > 32) {
        printf("Invalid IP address or prefix length!\n");
        return 1;
    }

    /* Calculate subnet mask */
    remaining = prefix;

    for (i = 0; i < 4; i++) {
        if (remaining >= 8) {
            mask[i] = 255;
            remaining -= 8;
        } else if (remaining > 0) {
            mask[i] = 256 - (1 << (8 - remaining));
            remaining = 0;
        } else {
            mask[i] = 0;
        }
    }

    /* Calculate network address */
    first[0] = a & mask[0];
    first[1] = b & mask[1];
    first[2] = c & mask[2];
    first[3] = d & mask[3];

    /* Calculate broadcast address */
    for (i = 0; i < 4; i++)
        last[i] = first[i] | (255 - mask[i]);

    printf("\n========== ORIGINAL NETWORK ==========\n");
    printf("Subnet Mask: %d.%d.%d.%d\n",
           mask[0], mask[1], mask[2], mask[3]);

    printf("First IP (Network): %d.%d.%d.%d\n",
           first[0], first[1], first[2], first[3]);

    printf("Last IP (Broadcast): %d.%d.%d.%d\n",
           last[0], last[1], last[2], last[3]);

    /* Original usable IP range */
    if (prefix >= 31) {
        printf("Usable IP Range: No traditional usable host range\n");
    } else {
        uint64_t network =
            ((uint64_t)first[0] << 24) |
            ((uint64_t)first[1] << 16) |
            ((uint64_t)first[2] << 8) |
            first[3];

        uint64_t broadcast =
            ((uint64_t)last[0] << 24) |
            ((uint64_t)last[1] << 16) |
            ((uint64_t)last[2] << 8) |
            last[3];

        network++;
        broadcast--;

        printf("Usable IP Range: %llu.%llu.%llu.%llu - ",
               (unsigned long long)((network >> 24) & 255),
               (unsigned long long)((network >> 16) & 255),
               (unsigned long long)((network >> 8) & 255),
               (unsigned long long)(network & 255));

        printf("%llu.%llu.%llu.%llu\n",
               (unsigned long long)((broadcast >> 24) & 255),
               (unsigned long long)((broadcast >> 16) & 255),
               (unsigned long long)((broadcast >> 8) & 255),
               (unsigned long long)(broadcast & 255));
    }

    /* Divide the original network into 4 equal subnets */
    printf("\n========== CREATE 4 SUBNETS ==========\n");

    if (prefix > 30) {
        printf("Cannot divide this IPv4 network into 4 valid subnets ");
        printf("using a longer IPv4 prefix.\n");
        return 0;
    }

    int newPrefix = prefix + 2;
    uint64_t totalAddresses = 1ULL << (32 - newPrefix);

    uint64_t baseNetwork =
        ((uint64_t)first[0] << 24) |
        ((uint64_t)first[1] << 16) |
        ((uint64_t)first[2] << 8) |
        first[3];

    printf("Original Prefix: /%d\n", prefix);
    printf("New Prefix: /%d\n", newPrefix);
    printf("Number of Subnets: 4\n");
    printf("Addresses per Subnet: %llu\n",
           (unsigned long long)totalAddresses);

    for (i = 0; i < 4; i++) {
        uint64_t subnetNetwork =
            baseNetwork + (uint64_t)i * totalAddresses;

        uint64_t subnetBroadcast =
            subnetNetwork + totalAddresses - 1;

        int m[4];
        int bits = newPrefix;

        for (int j = 0; j < 4; j++) {
            if (bits >= 8) {
                m[j] = 255;
                bits -= 8;
            } else if (bits > 0) {
                m[j] = 256 - (1 << (8 - bits));
                bits = 0;
            } else {
                m[j] = 0;
            }
        }

        printf("\n---------- SUBNET %d ----------\n", i + 1);

        printf("Subnet Mask: %d.%d.%d.%d\n",
               m[0], m[1], m[2], m[3]);

        printf("First IP (Network): %llu.%llu.%llu.%llu\n",
               (unsigned long long)((subnetNetwork >> 24) & 255),
               (unsigned long long)((subnetNetwork >> 16) & 255),
               (unsigned long long)((subnetNetwork >> 8) & 255),
               (unsigned long long)(subnetNetwork & 255));

        printf("Last IP (Broadcast): %llu.%llu.%llu.%llu\n",
               (unsigned long long)((subnetBroadcast >> 24) & 255),
               (unsigned long long)((subnetBroadcast >> 16) & 255),
               (unsigned long long)((subnetBroadcast >> 8) & 255),
               (unsigned long long)(subnetBroadcast & 255));

        if (newPrefix >= 31) {
            printf("Usable IP Range: No traditional usable host range\n");
        } else {
            uint64_t usableFirst = subnetNetwork + 1;
            uint64_t usableLast = subnetBroadcast - 1;

            printf("Usable IP Range: %llu.%llu.%llu.%llu - ",
                   (unsigned long long)((usableFirst >> 24) & 255),
                   (unsigned long long)((usableFirst >> 16) & 255),
                   (unsigned long long)((usableFirst >> 8) & 255),
                   (unsigned long long)(usableFirst & 255));

            printf("%llu.%llu.%llu.%llu\n",
                   (unsigned long long)((usableLast >> 24) & 255),
                   (unsigned long long)((usableLast >> 16) & 255),
                   (unsigned long long)((usableLast >> 8) & 255),
                   (unsigned long long)(usableLast & 255));
        }
    }

    return 0;
}

int main(void) {
    int server_fd, client_fd;
    struct sockaddr_in address;
    int opt = 1;

    setvbuf(stdout, NULL, _IONBF, 0);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 1) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("Subnet TCP server listening on port %d...\n", PORT);
    printf("Waiting for a client connection...\n");

    client_fd = accept(server_fd, NULL, NULL);
    if (client_fd < 0) {
        perror("accept");
        close(server_fd);
        return 1;
    }

    printf("Client connected. Running subnet calculator.\n");
    close(server_fd);

    if (dup2(client_fd, STDIN_FILENO) < 0 ||
        dup2(client_fd, STDOUT_FILENO) < 0) {
        perror("dup2");
        close(client_fd);
        return 1;
    }
    close(client_fd);

    int result = runSubnetCalculator();
    fflush(stdout);
    return result;
}

