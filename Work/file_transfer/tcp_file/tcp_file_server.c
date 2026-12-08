
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdint.h>

#define PORT 8080
#define SIZE 1024

int sendAll(int sock, const void *data, size_t length)
{
    size_t sent = 0;

    while (sent < length) {
        int n = send(sock, (char *)data + sent,
                     length - sent, 0);
        if (n <= 0) return 0;
        sent += n;
    }
    return 1;
}

int main()
{
    int sock, choice;
    struct sockaddr_in server;
    char ip[50], filename[100];
    char buffer[SIZE];
    FILE *fp;

    printf("Enter Receiver IP address: ");
    scanf("%49s", ip);

    printf("\nSelect file type:\n");
    printf("1. Script file (script.py)\n");
    printf("2. Text file (text.txt)\n");
    printf("3. Audio file (audio.mp3)\n");
    printf("4. Video file (video.mp4)\n");
    printf("Enter choice: ");
    scanf("%d", &choice);

    switch (choice) {
        case 1: strcpy(filename, "script.py"); break;
        case 2: strcpy(filename, "text.txt"); break;
        case 3: strcpy(filename, "audio.mp3"); break;
        case 4: strcpy(filename, "video.mp4"); break;
        default:
            printf("Invalid choice.\n");
            return 1;
    }

    fp = fopen(filename, "rb");
    if (!fp) {
        perror("File opening");
        return 1;
    }

    fseek(fp, 0, SEEK_END);
    long fileSize = ftell(fp);
    rewind(fp);

    if (fileSize < 0) {
        printf("Unable to determine file size.\n");
        fclose(fp);
        return 1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket");
        fclose(fp);
        return 1;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    if (inet_pton(AF_INET, ip, &server.sin_addr) != 1) {
        printf("Invalid IP address.\n");
        fclose(fp);
        close(sock);
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0) {
        perror("Connection");
        fclose(fp);
        close(sock);
        return 1;
    }

    // Send filename length
    uint32_t nameLen = htonl(strlen(filename));
    if (!sendAll(sock, &nameLen, sizeof(nameLen)) ||
        !sendAll(sock, filename, strlen(filename))) {
        perror("Sending filename");
        return 1;
    }

    // Send file size as 64-bit network byte order
    uint32_t sizeParts[2];
    uint64_t size = (uint64_t)fileSize;

    sizeParts[0] = htonl((uint32_t)(size >> 32));
    sizeParts[1] = htonl((uint32_t)size);

    if (!sendAll(sock, sizeParts, sizeof(sizeParts))) {
        perror("Sending file size");
        return 1;
    }

    // Send file contents
    size_t n;
    while ((n = fread(buffer, 1, SIZE, fp)) > 0) {
        if (!sendAll(sock, buffer, n)) {
            perror("Sending file");
            fclose(fp);
            close(sock);
            return 1;
        }
    }

    if (ferror(fp)) {
        perror("File reading");
    } else {
        printf("\nFile sent successfully: %s\n", filename);
        printf("File size: %ld bytes\n", fileSize);
    }

    fclose(fp);
    shutdown(sock, SHUT_WR);
    close(sock);

    return 0;
}
