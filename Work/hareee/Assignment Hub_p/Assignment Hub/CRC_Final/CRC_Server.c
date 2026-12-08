#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8000
#define SIZE 4096

int valid(char s[]) {
    if (!s[0]) return 0;
    for (int i = 0; s[i]; i++)
        if (s[i] != '0' && s[i] != '1') return 0;
    return 1;
}

void divide(char a[], char b[], char r[]) {
    char t[SIZE];
    int n = strlen(a), m = strlen(b);

    strcpy(t, a);

    for (int i = 0; i <= n - m; i++)
        if (t[i] == '1')
            for (int j = 0; j < m; j++)
                t[i + j] = (t[i + j] == b[j]) ? '0' : '1';

    strcpy(r, t + n - m + 1);
}

int main() {
    int s, c;
    struct sockaddr_in sa, ca;
    socklen_t l = sizeof(ca);
    char b[SIZE], d[SIZE], g[SIZE], r[SIZE];

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = INADDR_ANY;
    sa.sin_port = htons(PORT);

    if (bind(s, (struct sockaddr *)&sa, sizeof(sa)) < 0 ||
        listen(s, 5) < 0) {
        perror("Server");
        close(s);
        return 1;
    }

    printf("CRC Server waiting on port %d...\n", PORT);

    c = accept(s, (struct sockaddr *)&ca, &l);
    if (c < 0) {
        perror("accept");
        close(s);
        return 1;
    }

    int n = 0;
    while (n < SIZE - 1) {
        int k = recv(c, b + n, SIZE - 1 - n, 0);
        if (k <= 0) break;
        n += k;
        if (memchr(b, '\n', n)) break;
    }

    b[n] = '\0';
    char *p = strchr(b, '\n');
    if (p) *p = '\0';

    p = strchr(b, '|');

    if (!p) {
        printf("Invalid message received.\n");
    } else {
        *p = '\0';
        strcpy(d, b);
        strcpy(g, p + 1);

        if (!valid(d) || !valid(g) || strlen(g) < 2 ||
            g[0] != '1' || strlen(d) < strlen(g)) {
            printf("Invalid codeword or key.\n");
        } else {
            divide(d, g, r);

            printf("\nReceived codeword: %s\n", d);
            printf("key bits: %s\n", g);
            printf("Remainder after XOR division: %s\n", r);

            int err = 0;
            for (int i = 0; r[i]; i++)
                if (r[i] != '0') {
                    err = 1;
                    break;
                }

            if (err)
                printf("Result: Error detected in received data.\n");
            else
                printf("Result: No error detected. Data accepted.\n");
        }
    }

    close(c);
    close(s);
    return 0;
}

