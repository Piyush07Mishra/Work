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

// Checks if the user's terminal entry is already native binary stream data
int is_binary_string(const char *str) {
    int len = strlen(str);
    if (len == 0) return 0;
    for (int i = 0; i < len; i++) {
        if (str[i] != '0' && str[i] != '1') {
            return 0; // Found a character that isn't a 0 or 1
        }
    }
    return 1; // Content contains exclusively binary elements
}

void text_to_binary(const char *text, char *binary) {
    binary[0] = '\0';
    for (size_t i = 0; i < strlen(text); i++) {
        for (int j = 7; j >= 0; j--) {
            if ((text[i] >> j) & 1) {
                strcat(binary, "1");
            } else {
                strcat(binary, "0");
            }
        }
    }
}

int main() {
    int sockfd;
    struct sockaddr_in server_addr;
    char input_buffer[256];
    char binary_data[2048] = {0};
    int was_already_binary = 0;

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    printf("Enter input string (Text or raw Binary): ");
    if (fgets(input_buffer, sizeof(input_buffer), stdin) != NULL) {
        input_buffer[strcspn(input_buffer, "\n")] = '\0';
    }

    // Determine processing logic path
    if (is_binary_string(input_buffer)) {
        was_already_binary = 1;
        strcpy(binary_data, input_buffer);
        printf("[Client] Detected raw binary string. Bypassing conversion.\n");
    } else {
        was_already_binary = 0;
        text_to_binary(input_buffer, binary_data);
        printf("[Client] Detected plain text. Converting to binary...\n");
    }

    int total_bits = strlen(binary_data);
    printf("[Client] Output Bit Stream: %s\n\n", binary_data);

    // 1. Handshake the total bits count and stream classification format
    sendto(sockfd, &total_bits, sizeof(total_bits), 0, (const struct sockaddr *)&server_addr, sizeof(server_addr));
    usleep(1000);
    sendto(sockfd, &was_already_binary, sizeof(was_already_binary), 0, (const struct sockaddr *)&server_addr, sizeof(server_addr));
    usleep(100000);

    // 2. Perform sequential transmission hops tied directly to bit position indices
    printf("[Client] Starting Position-Based FHSS Transmission...\n");
    for (int i = 0; i < total_bits; i++) {
        FHSS_Packet packet;
        
        // Channel selection mapping mirrors exactly the 0 to 7 byte position index
        int position_in_byte = i % 8; 
        packet.channel = CHANNELS[position_in_byte];
        packet.bit = binary_data[i];

        printf("[Client] Bit Index %d -> Hopping to %d Hz -> Transmitting: %c\n", 
               position_in_byte, packet.channel, packet.bit);

        sendto(sockfd, &packet, sizeof(packet), 0, (const struct sockaddr *)&server_addr, sizeof(server_addr));
        usleep(100000); 
    }

    printf("[Client] Transmission complete.\n");
    close(sockfd);
    return 0;
}
