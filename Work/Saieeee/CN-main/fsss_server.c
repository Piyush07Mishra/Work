#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

// Custom frequencies mapped directly to the bit position indices (0 to 7)
int CHANNELS[] = {200, 300, 400, 500, 600, 700, 800, 900};

typedef struct {
    int channel;
    char bit;
} FHSS_Packet;

void binary_to_text(const char *binary, char *text) {
    int len = strlen(binary);
    int text_idx = 0;
    for (int i = 0; i < len; i += 8) {
        char byte[9] = {0};
        strncpy(byte, &binary[i], 8);
        if (strlen(byte) == 8) {
            text[text_idx++] = (char)strtol(byte, NULL, 2);
        }
    }
    text[text_idx] = '\0';
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    FHSS_Packet packet;
    
    char received_binary[2048] = {0};
    int bits_received = 0;
    int expected_total_bits;
    int was_already_binary;

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("[Server] Initializing FHSS Receiver on Port %d...\n", PORT);

    // 1. Handshake the bit configuration metadata
    printf("[Server] Waiting for transmission handshake...\n");
    recvfrom(sockfd, &expected_total_bits, sizeof(expected_total_bits), 0, (struct sockaddr *)&client_addr, &addr_len);
    recvfrom(sockfd, &was_already_binary, sizeof(was_already_binary), 0, (struct sockaddr *)&client_addr, &addr_len);
    printf("[Server] Handshake success. Expecting %d bits.\n\n", expected_total_bits);

    // 2. Receive each bit using the explicit bit-position frequency map
    while (bits_received < expected_total_bits) {
        // Calculate the place value index relative to a byte boundary (0 to 7)
        int position_in_byte = bits_received % 8;
        int expected_channel = CHANNELS[position_in_byte];

        recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&client_addr, &addr_len);

        if (packet.channel == expected_channel) {
            printf("[Server] Tuned to Bit Position %d (%d Hz) -> Received bit: %c\n", 
                   position_in_byte, expected_channel, packet.bit);
            received_binary[bits_received++] = packet.bit;
        } else {
            printf("[Server] Error: Hop Desynchronization! Expected %d Hz, packet arrived on %d Hz.\n", 
                   expected_channel, packet.channel);
        }
    }

    printf("\n--- Server Output ---\n");
    printf("Final Reassembled Binary: %s\n", received_binary);
    
    // 3. Conditionally decode back to characters only if it wasn't raw binary input
    if (was_already_binary) {
        printf("Decoded Message: [Skipped - Input was already structural raw binary data]\n\n");
    } else {
        char decoded_text[256] = {0};
        binary_to_text(received_binary, decoded_text);
        printf("Decoded Message: %s\n\n", decoded_text);
    }

    close(sockfd);
    return 0;
}

