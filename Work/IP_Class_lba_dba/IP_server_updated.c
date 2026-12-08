#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 8192

/* Convert one decimal octet into exactly 8 binary characters. */
void octet_to_binary(unsigned int value, char binary[])
{
    int i;
    for (i = 7; i >= 0; i--)
        binary[7 - i] = ((value >> i) & 1U) ? '1' : '0';
    binary[8] = '\0';
}

/* Convert all four octets into dotted binary notation. */
void ip_to_binary(const unsigned int octet[], char binary_ip[])
{
    char b1[9], b2[9], b3[9], b4[9];

    octet_to_binary(octet[0], b1);
    octet_to_binary(octet[1], b2);
    octet_to_binary(octet[2], b3);
    octet_to_binary(octet[3], b4);

    snprintf(binary_ip, 40, "%s.%s.%s.%s", b1, b2, b3, b4);
}

/* Read and validate exactly four IPv4 decimal octets. */
int parse_ip(const char *ip, unsigned int octet[])
{
    char extra;
    int count = sscanf(ip, "%u.%u.%u.%u%c",
                       &octet[0], &octet[1], &octet[2], &octet[3], &extra);

    if (count != 4)
        return 0;

    for (int i = 0; i < 4; i++) {
        if (octet[i] > 255)
            return 0;
    }
    return 1;
}

int main(void)
{
    int sockfd, bytes;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    char ip[50];
    char result[BUFFER_SIZE];
    char binary_ip[40];
    char first_binary[9];
    char network_binary[40];
    char broadcast_binary[40];

    unsigned int octet[4];
    unsigned int network_id[4];
    unsigned int direct_broadcast[4];

    int class_type = 0;
    int network_bits = 0, host_bits = 0;
    int fixed_class_bits = 0, variable_network_bits = 0;
    uint64_t number_of_networks = 0, number_of_hosts = 0;
    const char *class_name = "";
    const char *prefix_pattern = "";

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(sockfd, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        return 1;
    }

    printf("========== IPv4 CLASS ANALYSIS SERVER ==========\n");
    printf("Waiting for IP address on UDP port %d...\n", PORT);

    bytes = recvfrom(sockfd, ip, sizeof(ip) - 1, 0,
                     (struct sockaddr *)&client_addr, &client_len);
    if (bytes < 0) {
        perror("Receiving IP failed");
        close(sockfd);
        return 1;
    }
    ip[bytes] = '\0';

    printf("\nReceived IP address: %s\n", ip);
    memset(result, 0, sizeof(result));

    if (!parse_ip(ip, octet)) {
        snprintf(result, sizeof(result),
                 "Invalid IPv4 address. Enter four octets from 0 to 255, "
                 "for example 192.168.1.10\n");
        sendto(sockfd, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client_addr, client_len);
        close(sockfd);
        return 0;
    }

    /* Convert to binary BEFORE identifying the class. */
    ip_to_binary(octet, binary_ip);
    octet_to_binary(octet[0], first_binary);

    /*
       Identify class from leading binary bits, not decimal ranges:
       0xxxxxxx  = A
       10xxxxxx  = B
       110xxxxx  = C
       1110xxxx  = D
       1111xxxx  = E
    */
    if (first_binary[0] == '0') {
        class_type = 1;
        class_name = "A";
        prefix_pattern = "0";
        network_bits = 8;
        host_bits = 24;
        fixed_class_bits = 1;
    } else if (first_binary[0] == '1' && first_binary[1] == '0') {
        class_type = 2;
        class_name = "B";
        prefix_pattern = "10";
        network_bits = 16;
        host_bits = 16;
        fixed_class_bits = 2;
    } else if (first_binary[0] == '1' &&
               first_binary[1] == '1' &&
               first_binary[2] == '0') {
        class_type = 3;
        class_name = "C";
        prefix_pattern = "110";
        network_bits = 24;
        host_bits = 8;
        fixed_class_bits = 3;
    } else if (first_binary[0] == '1' &&
               first_binary[1] == '1' &&
               first_binary[2] == '1' &&
               first_binary[3] == '0') {
        class_type = 4;
        class_name = "D";
        prefix_pattern = "1110";
    } else {
        class_type = 5;
        class_name = "E";
        prefix_pattern = "1111";
    }

    int pos = snprintf(result, sizeof(result),
        "=============== IPv4 ADDRESS ANALYSIS ===============\n"
        "IP Address          : %s\n"
        "Binary IP Address   : %s\n"
        "First octet         : %u\n"
        "First octet binary  : %s\n\n"
        "CLASS IDENTIFICATION USING LEADING BITS\n"
        "Leading-bit pattern : %s\n"
        "Identified Class    : %s\n",
        ip, binary_ip, octet[0], first_binary, prefix_pattern, class_name);

    if (class_type >= 4) {
        pos += snprintf(result + pos, sizeof(result) - (size_t)pos,
            "\nClass %s is %s.\n"
            "Network ID          : Not applicable\n"
            "Direct broadcast    : Not applicable\n"
            "Number of networks  : Not applicable\n"
            "Hosts per network   : Not applicable\n"
            "Limited broadcast   : 255.255.255.255\n",
            class_name,
            class_type == 4 ? "used for multicast" : "reserved for experimental use");
    } else {
        /* Number of variable network bits = network bits - class prefix bits. */
        variable_network_bits = network_bits - fixed_class_bits;

        number_of_networks = 1ULL << variable_network_bits;
        number_of_hosts = (1ULL << host_bits) - 2ULL;

        /* Classful network ID: keep network octets, set host octets to zero. */
        for (int i = 0; i < 4; i++) {
            if (i < network_bits / 8)
                network_id[i] = octet[i];
            else
                network_id[i] = 0;
        }

        /* Directed broadcast: keep network part, set all host bits to one. */
        for (int i = 0; i < 4; i++) {
            if (i < network_bits / 8)
                direct_broadcast[i] = octet[i];
            else
                direct_broadcast[i] = 255;
        }

        char n1[9], n2[9], n3[9], n4[9];
        char d1[9], d2[9], d3[9], d4[9];

        for (int i = 0; i < 4; i++) {
            octet_to_binary(network_id[i], i == 0 ? n1 : i == 1 ? n2 : i == 2 ? n3 : n4);
            octet_to_binary(direct_broadcast[i], i == 0 ? d1 : i == 1 ? d2 : i == 2 ? d3 : d4);
        }

        snprintf(network_binary, sizeof(network_binary), "%s.%s.%s.%s",
                 n1, n2, n3, n4);
        snprintf(broadcast_binary, sizeof(broadcast_binary), "%s.%s.%s.%s",
                 d1, d2, d3, d4);

        pos += snprintf(result + pos, sizeof(result) - (size_t)pos,
            "\nCLASSFUL ADDRESS DETAILS\n"
            "Network bits         : %d\n"
            "Host bits            : %d\n"
            "Fixed class bits     : %d (%s)\n"
            "Variable network bits: %d - %d = %d\n"
            "\nNETWORK ID\n"
            "Binary               : %s\n"
            "Decimal              : %u.%u.%u.%u\n"
            "\nNUMBER OF NETWORKS\n"
            "Formula              : 2^%d\n"
            "Total                : %llu\n"
            "\nNUMBER OF HOSTS PER NETWORK\n"
            "Formula              : 2^%d - 2\n"
            "Usable hosts         : %llu\n"
            "\nLIMITED BROADCAST\n"
            "Binary               : 11111111.11111111.11111111.11111111\n"
            "Decimal              : 255.255.255.255\n"
            "\nDIRECTED BROADCAST\n"
            "Network bits kept; all host bits changed to 1.\n"
            "Binary               : %s\n"
            "Decimal              : %u.%u.%u.%u\n",
            network_bits, host_bits, fixed_class_bits, prefix_pattern,
            network_bits, fixed_class_bits, variable_network_bits,
            network_binary,
            network_id[0], network_id[1], network_id[2], network_id[3],
            variable_network_bits, (unsigned long long)number_of_networks,
            host_bits, (unsigned long long)number_of_hosts,
            broadcast_binary,
            direct_broadcast[0], direct_broadcast[1],
            direct_broadcast[2], direct_broadcast[3]);

        if (octet[0] == 0 || octet[0] == 127) {
            pos += snprintf(result + pos, sizeof(result) - (size_t)pos,
                "\nNOTE: The leading-bit pattern is Class A, but this address "
                "is in a reserved/special-use first-octet block "
                "(0/8 or 127/8), not an ordinary assignable Class A network.\n");
        }
    }

    printf("\n%s\n", result);

    if (sendto(sockfd, result, strlen(result) + 1, 0,
               (struct sockaddr *)&client_addr, client_len) < 0)
        perror("Sending result failed");
    else
        printf("Result sent to client.\n");

    close(sockfd);
    return 0;
}
