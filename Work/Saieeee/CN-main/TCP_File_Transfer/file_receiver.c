#include "file_transfer.h"
#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static int recv_all(int fd, void *buf, size_t len) {
    unsigned char *p = buf;
    while (len) {
        ssize_t n = recv(fd, p, len, 0);
        if (n < 0) { if (errno == EINTR) continue; perror("recv"); return -1; }
        if (n == 0) { fprintf(stderr, "Connection closed early.\n"); return -1; }
        p += n; len -= (size_t)n;
    }
    return 0;
}
static uint64_t from_be64(uint64_t x) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return ((uint64_t)ntohl((uint32_t)x) << 32) | ntohl((uint32_t)(x >> 32));
#else
    return x;
#endif
}
static int safe_name(const char *s) {
    return *s && !strstr(s, "..") && !strchr(s, '/') && !strchr(s, '\\');
}
int main(int argc, char **argv) {
    const char *port = argc > 1 ? argv[1] : "9020";
    char *endptr; long portno = strtol(port, &endptr, 10);
    if (*endptr || portno < 1 || portno > 65535) { fprintf(stderr, "Invalid port.\n"); return 1; }
    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) { perror("socket"); return 1; }
    int yes = 1; setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET; addr.sin_addr.s_addr = htonl(INADDR_ANY); addr.sin_port = htons((uint16_t)portno);
    if (bind(server, (struct sockaddr *)&addr, sizeof addr) < 0 || listen(server, 5) < 0) {
        perror("bind/listen"); close(server); return 1;
    }
    if (mkdir("received_files", 0755) < 0 && errno != EEXIST) { perror("mkdir"); close(server); return 1; }
    printf("TCP receiver listening on port %s. Save directory: received_files/\nPress Control+C to stop.\n", port);
    for (;;) {
        struct sockaddr_in peer; socklen_t plen = sizeof peer;
        int c = accept(server, (struct sockaddr *)&peer, &plen);
        if (c < 0) { if (errno == EINTR) continue; perror("accept"); continue; }
        char magic[4]; uint32_t nbe; uint64_t szbe;
        if (recv_all(c, magic, 4) || recv_all(c, &nbe, 4) || recv_all(c, &szbe, 8)) { close(c); continue; }
        uint32_t nl = ntohl(nbe); uint64_t size = from_be64(szbe);
        if (memcmp(magic, MAGIC, 4) || nl == 0 || nl > MAX_FILENAME || size > MAX_FILE_SIZE) {
            fprintf(stderr, "Rejected invalid transfer header.\n"); close(c); continue;
        }
        char name[MAX_FILENAME + 1];
        if (recv_all(c, name, nl)) { close(c); continue; }
        name[nl] = 0;
        if (!safe_name(name)) { fprintf(stderr, "Rejected unsafe filename.\n"); close(c); continue; }
        char out[512];
        if (snprintf(out, sizeof out, "received_files/%s", name) >= (int)sizeof out) { close(c); continue; }
        FILE *fp = fopen(out, "wb");
        if (!fp) { perror("fopen"); close(c); continue; }
        printf("\nReceiving %s (%" PRIu64 " bytes)\n", name, size);
        unsigned char buf[CHUNK_SIZE]; uint64_t total = 0; int failed = 0;
        while (total < size) {
            size_t want = size - total > CHUNK_SIZE ? CHUNK_SIZE : (size_t)(size - total);
            if (recv_all(c, buf, want) || fwrite(buf, 1, want, fp) != want) { failed = 1; break; }
            total += want;
            printf("\rReceived %" PRIu64 " / %" PRIu64 " bytes", total, size); fflush(stdout);
        }
        if (fclose(fp)) failed = 1;
        close(c);
        if (failed) { fprintf(stderr, "\nTransfer incomplete; removing partial file.\n"); remove(out); }
        else printf("\nSaved successfully: %s\n", out);
    }
}
