#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main() {
    int s, ones = 0;
    struct sockaddr_in a;
    char d[1000], f[2100];
    int j = 0;

    printf("Enter binary data: ");
    if (fgets(d, sizeof(d), stdin) == NULL)
        return 1;

    d[strcspn(d, "\n")] = '\0';

    for (int i = 0; d[i] != '\0'; i++) {
        if (d[i] != '0' && d[i] != '1') {
            printf("Enter only 0 and 1.\n");
            return 1;
        }
    }

    strcpy(f, "01111110");
    j = 8;

    for (int i = 0; d[i] != '\0'; i++) {
        f[j++] = d[i];

        if (d[i] == '1') {
            ones++;

            if (ones == 5) {
                f[j++] = '0';
                ones = 0;
            }
        } else {
            ones = 0;
        }
    }

    strcpy(f + j, "01111110");
    j += 8;
    f[j++] = '\n';
    f[j] = '\0';

    s = socket(AF_INET, SOCK_STREAM, 0);

    a.sin_family = AF_INET;
    a.sin_port = htons(8002);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);

    if (connect(s, (struct sockaddr *)&a, sizeof(a)) < 0) {
        perror("connect");
        close(s);
        return 1;
    }

    send(s, f, j, 0);
    printf("Sent frame: %s", f);

    close(s);
    return 0;
}
