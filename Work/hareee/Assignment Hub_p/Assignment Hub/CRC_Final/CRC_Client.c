#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8000
#define SIZE 2048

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
    char d[SIZE], g[SIZE], a[SIZE], r[SIZE];
    char c[SIZE], msg[SIZE * 2];

    printf("Enter data bits: ");
    if (scanf("%2047s", d) != 1) return 1;

    printf("Enter key bits: ");
    if (scanf("%2047s", g) != 1) return 1;

    int n = strlen(d), m = strlen(g);

    if (!valid(d) || !valid(g) || m < 2 ||
        g[0] != '1' || n + m >= SIZE) {
        printf("Invalid input.\n");
        return 1;
    }

    strcpy(a, d);
    for (int i = 0; i < m - 1; i++)
        a[n + i] = '0';
    a[n + m - 1] = '\0';

    divide(a, g, r);

    strcpy(c, d);
    strcat(c, r);

    printf("\nData bits: %s\n", d);
    printf("key bits: %s\n", g);
    printf("Dividend: %s\n", a);
    printf("CRC remainder: %s\n", r);
    printf("Transmitted codeword: %s\n", c);

    int len = snprintf(msg, sizeof(msg), "%s|%s\n", c, g);

    if (len < 0 || len >= sizeof(msg)) {
        printf("Message too long.\n");
        return 1;
    }

    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in sa = {0};
    sa.sin_family = AF_INET;
    sa.sin_port = htons(PORT);
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(s, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
        perror("connect");
        close(s);
        return 1;
    }

    int sent = 0;
    while (sent < len) {
        int k = send(s, msg + sent, len - sent, 0);
        if (k <= 0) {
            perror("send");
            close(s);
            return 1;
        }
        sent += k;
    }

    printf("Codeword sent to server.\n");
    close(s);
    return 0;
}
