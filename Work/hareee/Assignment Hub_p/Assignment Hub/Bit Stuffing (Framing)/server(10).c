#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main() {
    int s, c;
    struct sockaddr_in a;
    char f[4096], d[4096], ch;
    int n = 0, j = 0, ones = 0;

    s = socket(AF_INET, SOCK_STREAM, 0);

    a.sin_family = AF_INET;
    a.sin_port = htons(8002);
    a.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&a, sizeof(a));
    listen(s, 5);

    printf("Waiting for client...\n");
    c = accept(s, NULL, NULL);

    while (recv(c, &ch, 1, 0) > 0 && ch != '\n') {
        if (n < sizeof(f) - 1)
            f[n++] = ch;
    }
    f[n] = '\0';

    printf("Received frame: %s\n", f);

    if (n >= 16 &&
        strncmp(f, "01111110", 8) == 0 &&
        strcmp(f + n - 8, "01111110") == 0) {

        for (int i = 8; i < n - 8; i++) {
            if (f[i] == '1') {
                d[j++] = '1';
                ones++;

                if (ones == 5) {
                    if (i + 1 < n - 8 && f[i + 1] == '0')
                        i++;
                    ones = 0;
                }
            } else {
                d[j++] = '0';
                ones = 0;
            }
        }

        d[j] = '\0';
        printf("Original data: %s\n", d);
    } else {
        printf("Invalid frame.\n");
    }

    close(c);
    close(s);
    return 0;
}
