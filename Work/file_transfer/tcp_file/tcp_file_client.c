
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <stdint.h>

#define PORT 8080
#define SIZE 1024

int receiveAll(int sock, void *data, size_t length)
{
    size_t received = 0;

    while (received < length) {
        int n = recv(sock, (char *)data + received,
                     length - received, 0);
        if (n <= 0) return 0;
        received += n;
    }
    return 1;
}

int main()
{
    int server, client;
    struct sockaddr_in addr, clientAddr;
    socklen_t len = sizeof(clientAddr);

    char filename[100];
    char buffer[SIZE];
    uint32_t nameLen;
    uint64_t fileSize;
    FILE *fp;

    server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        perror("Socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, (struct sockaddr *)&addr,
             sizeof(addr)) < 0) {
        perror("Bind");
        return 1;
    }

    listen(server, 5);

    printf("TCP Receiver waiting for sender...\n");

    client = accept(server, (struct sockaddr *)&clientAddr, &len);
    if (client < 0) {
        perror("Accept");
        return 1;
    }

    // Receive filename length
    if (!receiveAll(client, &nameLen, sizeof(nameLen))) {
        printf("Filename length not received.\n");
        return 1;
    }

    nameLen = ntohl(nameLen);

    if (nameLen == 0 || nameLen >= sizeof(filename)) {
        printf("Invalid filename length.\n");
        return 1;
    }

    // Receive filename
    if (!receiveAll(client, filename, nameLen)) {
        printf("Filename not received.\n");
        return 1;
    }
    filename[nameLen] = '\0';

    // Receive file size
    if (!receiveAll(client, &fileSize, sizeof(fileSize))) {
        printf("File size not received.\n");
        return 1;
    }

    // Convert network byte order to host byte order
    uint32_t sizeParts[2];
    memcpy(sizeParts, &fileSize, sizeof(fileSize));

    uint64_t size = ((uint64_t)ntohl(sizeParts[0]) << 32)
                  | ntohl(sizeParts[1]);

    // Prevent directory/path traversal
    if (strchr(filename, '/') || strchr(filename, '\\')) {
        printf("Invalid filename.\n");
        return 1;
    }

    char outputName[120];
    snprintf(outputName, sizeof(outputName), "received_%s", filename);

    fp = fopen(outputName, "wb");
    if (!fp) {
        perror("File creation");
        return 1;
    }

    uint64_t remaining = size;

    while (remaining > 0) {
        size_t wanted = remaining > SIZE ? SIZE : (size_t)remaining;

        if (!receiveAll(client, buffer, wanted)) {
            printf("File transfer interrupted.\n");
            fclose(fp);
            close(client);
            close(server);
            return 1;
        }

        if (fwrite(buffer, 1, wanted, fp) != wanted) {
            perror("File writing");
            fclose(fp);
            return 1;
        }

        remaining -= wanted;
    }

    fclose(fp);

    printf("\nFile received successfully: %s\n", outputName);
    printf("File size: %llu bytes\n", (unsigned long long)size);

    close(client);
    close(server);

    return 0;
}
