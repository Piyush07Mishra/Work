#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main() {

    int server_fd, client_fd;
    struct sockaddr_in server, client;
    socklen_t client_len = sizeof(client);

    char ip[50];
    int subnets;
    int required[20];

    /* Create socket */
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    /* Bind */
    if (bind(server_fd,
             (struct sockaddr *)&server,
             sizeof(server)) < 0) {
        perror("Bind failed");
        return 1;
    }

    /* Listen */
    listen(server_fd, 5);

    printf("Server waiting...\n");

    /* Accept client */
    client_fd = accept(server_fd,
                       (struct sockaddr *)&client,
                       &client_len);

    if (client_fd < 0) {
        perror("Accept failed");
        return 1;
    }

    /* Receive IP */
    recv(client_fd, ip, sizeof(ip), 0);

    /* Receive number of subnets */
    recv(client_fd, &subnets, sizeof(subnets), 0);

    /* Receive required IPs */
    recv(client_fd, required, sizeof(required), 0);

    /* Extract IP octets */
    int a, b, c, d;

    sscanf(ip, "%d.%d.%d.%d", &a, &b, &c, &d);

    /* Determine class */

    char className;
    int hostBits;

    if (a >= 1 && a <= 126) {

        className = 'A';
        hostBits = 24;
    }
    else if (a >= 128 && a <= 191) {

        className = 'B';
        hostBits = 16;
    }
    else if (a >= 192 && a <= 223) {

        className = 'C';
        hostBits = 8;
    }
    else {

        printf("Class D/E addresses are not supported.\n");

        close(client_fd);
        close(server_fd);

        return 0;
    }

    /*
       Sort requirements from largest to smallest
    */

    for (int i = 0; i < subnets - 1; i++) {

        for (int j = i + 1; j < subnets; j++) {

            if (required[i] < required[j]) {

                int temp = required[i];
                required[i] = required[j];
                required[j] = temp;
            }
        }
    }

    /*
       Convert host portion into one number
    */

    int current;

    if (className == 'A') {

        current = (b << 16) | (c << 8) | d;
    }
    else if (className == 'B') {

        current = (c << 8) | d;
    }
    else {

        current = d;
    }

    printf("\n===============================================\n");
    printf("              VLSM SUBNETTING\n");
    printf("===============================================\n");

    printf("IP Address              : %s\n", ip);
    printf("Number of Subnets       : %d\n", subnets);
    printf("Class                   : %c\n", className);

    printf("\n===============================================================\n");

    printf("Subnet     Required IPs     Subnet ID              Broadcast ID          Subnet Mask\n");

    printf("===============================================================\n");

    for (int i = 0; i < subnets; i++) {

        /*
           Find smallest power of 2
           that can accommodate required IPs
        */

        int subnetSize = 1;

        while (subnetSize < required[i]) {
            subnetSize *= 2;
        }

        /*
           Broadcast address
        */

        int broadcast = current + subnetSize - 1;

        /*
           Convert subnet ID and broadcast ID
           into individual octets
        */

        int networkB, networkC, networkD;
        int broadcastB, broadcastC, broadcastD;

        if (className == 'A') {

            networkB = (current >> 16) & 255;
            networkC = (current >> 8) & 255;
            networkD = current & 255;

            broadcastB = (broadcast >> 16) & 255;
            broadcastC = (broadcast >> 8) & 255;
            broadcastD = broadcast & 255;
        }

        else if (className == 'B') {

            networkB = b;
            networkC = (current >> 8) & 255;
            networkD = current & 255;

            broadcastB = b;
            broadcastC = (broadcast >> 8) & 255;
            broadcastD = broadcast & 255;
        }

        else {

            networkB = b;
            networkC = c;
            networkD = current & 255;

            broadcastB = b;
            broadcastC = c;
            broadcastD = broadcast & 255;
        }

        /*
           ==============================
           SUBNET MASK CALCULATION
           ==============================

           Find number of host bits
           from subnet size.

           128 -> 7 host bits
           64  -> 6 host bits
           32  -> 5 host bits
           8   -> 3 host bits
        */

        int hostBitsForSubnet = 0;
        int temp = subnetSize;

        while (temp > 1) {

            temp = temp / 2;
            hostBitsForSubnet++;
        }

        /*
           IMPORTANT:
           Mask is calculated over 32 bits.
        */

        int maskBits = 32 - hostBitsForSubnet;

        int mask1 = 255;
        int mask2 = 255;
        int mask3 = 255;
        int mask4 = 255;

        if (maskBits < 8) {

            mask1 = 256 - (1 << (8 - maskBits));
            mask2 = 0;
            mask3 = 0;
            mask4 = 0;
        }

        else if (maskBits < 16) {

            mask2 = 256 - (1 << (16 - maskBits));
            mask3 = 0;
            mask4 = 0;
        }

        else if (maskBits < 24) {

            mask3 = 256 - (1 << (24 - maskBits));
            mask4 = 0;
        }

        else if (maskBits < 32) {

            mask4 = 256 - (1 << (32 - maskBits));
        }

        /*
           Print result
        */

        printf("%-10d %-16d ",
               i + 1,
               required[i]);

        printf("%d.%d.%d.%d        ",
               a,
               networkB,
               networkC,
               networkD);

        printf("%d.%d.%d.%d        ",
               a,
               broadcastB,
               broadcastC,
               broadcastD);

        printf("%d.%d.%d.%d\n",
               mask1,
               mask2,
               mask3,
               mask4);

        /*
           Move to next subnet
        */

        current = current + subnetSize;
    }

    printf("===============================================================\n");

    close(client_fd);
    close(server_fd);

    return 0;
}