#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8000

void deframing(int type, char *f, char *d) {
    int j = 0, c = 0, n = strlen(f);

    if (type == 1) {
        char *p = strchr(f, ':');

        if (!p) {
            d[0] = '\0';
            return;
        }

        *p = '\0';
        int len = atoi(f);
        p++;

        if (len < 0 || strlen(p) != (size_t)len) {
            d[0] = '\0';
            return;
        }

        strcpy(d, p);
    }
    else if (type == 2) {
        for (int i = 1; i < n - 1; i++) {
            if (f[i] == 'E' && i + 1 < n - 1)
                i++;

            d[j++] = f[i];
        }

        d[j] = '\0';
    }
    else if (type == 3) {
        if (n < 16 || strncmp(f, "01111110", 8) != 0 ||
            strcmp(f + n - 8, "01111110") != 0) {
            d[0] = '\0';
            return;
        }

        for (int i = 8; i < n - 8; i++) {
            d[j++] = f[i];

            if (f[i] == '1') {
                c++;

                if (c == 5) {
                    if (i + 1 < n - 8 && f[i + 1] == '0')
                        i++;
                    c = 0;
                }
            } else {
                c = 0;
            }
        }

        d[j] = '\0';
    }
    else {
        d[0] = '\0';
    }
}

int main() {
    int s, c;
    char msg[4096] = {0}, d[2048] = {0};

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("Socket failed");
        return 1;
    }

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = INADDR_ANY;
    a.sin_port = htons(PORT);

    if (bind(s, (struct sockaddr *)&a, sizeof(a)) < 0 ||
        listen(s, 5) < 0) {
        perror("Server error");
        close(s);
        return 1;
    }

    printf("Framing Server listening on port %d...\n", PORT);

    c = accept(s, NULL, NULL);
    if (c < 0) {
        perror("Accept failed");
        close(s);
        return 1;
    }

    printf("Client connected!\n");

    int n = 0;
    char ch;

    while (n < sizeof(msg) - 1) {
        int k = recv(c, &ch, 1, 0);

        if (k <= 0 || ch == '\n')
            break;

        msg[n++] = ch;
    }

    msg[n] = '\0';

    char *p = strchr(msg, '|');

    if (!p) {
        printf("Invalid frame received.\n");
        close(c);
        close(s);
        return 1;
    }

    *p = '\0';
    int type = atoi(msg);
    char *f = p + 1;

    if (type < 1 || type > 3) {
        printf("Invalid framing method.\n");
        close(c);
        close(s);
        return 1;
    }

    printf("Received Frame: %s\n", f);

    deframing(type, f, d);

    printf("Extracted Original Data: %s\n", d);

    close(c);
    close(s);
    return 0;
}
