#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

/* Convert an IPv4 address to binary.
   count = number of IP octets to keep.
   fill = value used for the remaining octets (0 or 255). */
void to_binary(int ip_parts[], int count, int fill, char output[]) {
    output[0] = '\0';

    for (int i = 0; i < 4; i++) {
        int value = (i < count) ? ip_parts[i] : fill;
        char bits[9];

        for (int bit = 7; bit >= 0; bit--)
            bits[7 - bit] = ((value >> bit) & 1) + '0';

        bits[8] = '\0';

        if (i > 0) strcat(output, ".");
        strcat(output, bits);
    }
}

int main(void) {
    int server_socket, ip_parts[4];
    int class_no, network_octets, network_bits, host_bits;
    int first_octet, host_id = 0, networks, hosts;
    char ip[50], result[2048] = "";
    char binary_ip[40], network_binary[40], broadcast_binary[40];

    struct sockaddr_in server = {0}, client;
    socklen_t client_size = sizeof(client);

    /* Create UDP socket */
    server_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (server_socket < 0) {
        perror("socket");
        return 1;
    }

    /* Set server IP and port */
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    /* Bind socket */
    if (bind(server_socket, (struct sockaddr *)&server, sizeof(server)) < 0) {
        perror("bind");
        close(server_socket);
        return 1;
    }

    printf("Waiting for an IP address on port %d...\n", PORT);

    /* Receive IP from client */
    int received = recvfrom(server_socket, ip, sizeof(ip) - 1, 0,
                            (struct sockaddr *)&client, &client_size);
    if (received < 0) {
        perror("recvfrom");
        close(server_socket);
        return 1;
    }
    ip[received] = '\0';

    /* Validate IP and convert it into four octets */
    struct in_addr parsed_ip;
    if (inet_pton(AF_INET, ip, &parsed_ip) != 1) {
        strcpy(result, "Invalid IPv4 address.\n");
        sendto(server_socket, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client, client_size);
        close(server_socket);
        return 0;
    }

    unsigned char *bytes = (unsigned char *)&parsed_ip.s_addr;
    for (int i = 0; i < 4; i++)
        ip_parts[i] = bytes[i];

    first_octet = ip_parts[0];
    to_binary(ip_parts, 4, 0, binary_ip);

    /* Find IP class using the first octet */
    if (first_octet >= 1 && first_octet <= 126) class_no = 1;
    else if (first_octet >= 128 && first_octet <= 191) class_no = 2;
    else if (first_octet >= 192 && first_octet <= 223) class_no = 3;
    else if (first_octet >= 224 && first_octet <= 239) class_no = 4;
    else class_no = 5;

    snprintf(result, sizeof(result), "IP Address: %s\nBinary IP: %s\n",
             ip, binary_ip);

    /* Class A, B, and C have network and host parts */
    if (class_no <= 3) {
        const char *class_name = class_no == 1 ? "A" :
                                 class_no == 2 ? "B" : "C";
        const char *class_range = class_no == 1 ? "1-126" :
                                  class_no == 2 ? "128-191" : "192-223";

        network_bits = class_no * 8;
        host_bits = 32 - network_bits;
        network_octets = network_bits / 8;

        /* Network ID has host bits set to 0.
           Broadcast address has host bits set to 1. */
        to_binary(ip_parts, network_octets, 0, network_binary);
        to_binary(ip_parts, network_octets, 255, broadcast_binary);

        for (int i = network_octets; i < 4; i++)
            host_id = host_id * 256 + ip_parts[i];

        networks = 1 << (network_bits - class_no);
        hosts = (1 << host_bits) - 2;

        int net[4] = {0, 0, 0, 0};
        int broadcast[4] = {0, 0, 0, 255};
        for (int i = 0; i < network_octets; i++) {
            net[i] = ip_parts[i];
            broadcast[i] = ip_parts[i];
        }
        for (int i = network_octets; i < 4; i++)
            broadcast[i] = 255;

        snprintf(result + strlen(result), sizeof(result) - strlen(result),
                 "Class: %s (range %s)\n"
                 "Network bits: %d\nHost bits: %d\n"
                 "Network ID: %d.%d.%d.%d\nHost ID: %d\n"
                 "Number of networks: %d\nHosts per network: %d\n"
                 "Network binary: %s\n"
                 "Directed broadcast: %d.%d.%d.%d\n"
                 "Broadcast binary: %s\n"
                 "Limited broadcast: 255.255.255.255\n",
                 class_name, class_range, network_bits, host_bits,
                 net[0], net[1], net[2], net[3], host_id,
                 networks, hosts, network_binary,
                 broadcast[0], broadcast[1], broadcast[2], broadcast[3],
                 broadcast_binary);
    } else {
        snprintf(result + strlen(result), sizeof(result) - strlen(result),
                 "Class: %s (range %s)\n"
                 "Network ID: N/A\nHost ID: N/A\n"
                 "Number of networks: N/A\nHosts per network: N/A\n"
                 "Limited broadcast: 255.255.255.255\n",
                 class_no == 4 ? "D" : "E",
                 class_no == 4 ? "224-239" : "240-255");
    }

    printf("%s", result);

    /* Send result back to client */
    if (sendto(server_socket, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client, client_size) < 0)
        perror("sendto");

    close(server_socket);
    return 0;
}

