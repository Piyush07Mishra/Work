#include "file_transfer.h"
#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <netdb.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int send_all(int fd, const void *buf, size_t len) {
    const unsigned char *p = buf;
    while (len) {
        ssize_t n = send(fd, p, len, 0);
        if (n < 0) { if (errno == EINTR) continue; perror("send"); return -1; }
        if (n == 0) return -1;
        p += n; len -= (size_t)n;
    }
    return 0;
}
static uint64_t to_be64(uint64_t x) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return ((uint64_t)htonl((uint32_t)x) << 32) | htonl((uint32_t)(x >> 32));
#else
    return x;
#endif
}
int main(int argc, char **argv) {
    const char *host = argc > 1 ? argv[1] : "127.0.0.1";
    const char *port = argc > 2 ? argv[2] : "9020";
    char input[512], path[1024];
    printf("TCP File Sender -> %s:%s\nEnter filename: ", host, port);
    if (!fgets(input, sizeof input, stdin)) return 1;
    input[strcspn(input, "\r\n")] = 0;
    if (!*input) { fprintf(stderr, "Empty filename.\n"); return 1; }
    FILE *fp = fopen(input, "rb");
    if (!fp) {
        if (snprintf(path, sizeof path, "sender_files/%s", input) >= (int)sizeof path) return 1;
        fp = fopen(path, "rb");
    }
    if (!fp) { perror("Cannot open file"); return 1; }
    const char *name = strrchr(input, '/'); name = name ? name + 1 : input;
    size_t nl = strlen(name);
    if (!nl || nl > MAX_FILENAME) { fprintf(stderr, "Filename too long.\n"); fclose(fp); return 1; }
    if (fseek(fp, 0, SEEK_END)) { perror("fseek"); fclose(fp); return 1; }
    long end = ftell(fp);
    if (end < 0) { perror("ftell"); fclose(fp); return 1; }
    uint64_t size = (uint64_t)end; rewind(fp);
    if (size > MAX_FILE_SIZE) { fprintf(stderr, "File exceeds 1 GiB example limit.\n"); fclose(fp); return 1; }

    struct addrinfo hints = {0}, *res = NULL, *p;
    hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM;
    int e = getaddrinfo(host, port, &hints, &res);
    if (e) { fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(e)); fclose(fp); return 1; }
    int s = -1;
    for (p = res; p; p = p->ai_next) {
        s = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (s >= 0 && connect(s, p->ai_addr, p->ai_addrlen) == 0) break;
        if (s >= 0) close(s);
        s = -1;
    }
    freeaddrinfo(res);
    if (s < 0) { perror("Connect failed; start receiver first"); fclose(fp); return 1; }

    uint32_t nbe = htonl((uint32_t)nl); uint64_t szbe = to_be64(size);
    if (send_all(s, MAGIC, 4) || send_all(s, &nbe, 4) ||
        send_all(s, &szbe, 8) || send_all(s, name, nl)) {
        close(s); fclose(fp); return 1;
    }
    unsigned char buf[CHUNK_SIZE]; uint64_t sent = 0;
    while (sent < size) {
        size_t want = size - sent > CHUNK_SIZE ? CHUNK_SIZE : (size_t)(size - sent);
        size_t got = fread(buf, 1, want, fp);
        if (got != want) { fprintf(stderr, "Read error.\n"); close(s); fclose(fp); return 1; }
        if (send_all(s, buf, got)) { close(s); fclose(fp); return 1; }
        sent += got;
        printf("\rSent %" PRIu64 " / %" PRIu64 " bytes", sent, size); fflush(stdout);
    }
    shutdown(s, SHUT_WR);
    printf("\nTransfer sent: %s (%" PRIu64 " bytes)\n", name, size);
    close(s); fclose(fp); return 0;
}
