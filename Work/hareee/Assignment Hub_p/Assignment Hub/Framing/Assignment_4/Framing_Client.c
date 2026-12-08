#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define PORT 8000

void framing(int type, char *d, char *f) {
    int j = 0, c = 0;

    if (type == 1) {
        sprintf(f, "%zu:%s", strlen(d), d);
    }
    else if (type == 2) {
        f[j++] = 'F';

        for (int i = 0; d[i]; i++) {
            if (d[i] == 'F' || d[i] == 'E')
                f[j++] = 'E';
            f[j++] = d[i];
        }

        f[j++] = 'F';
        f[j] = '\0';
    }
    else if (type == 3) {
        strcpy(f, "01111110");
        j = 8;

        for (int i = 0; d[i]; i++) {
            f[j++] = d[i];

            if (d[i] == '1') {
                c++;
                if (c == 5) {
                    f[j++] = '0';
                    c = 0;
                }
            } else {
                c = 0;
            }
        }

        strcpy(f + j, "01111110");
    }
}

int main() {
    int s, choice;
    char d[1024], f[2048], msg[4096];

    printf("1. Byte Count\n2. Byte Stuffing\n3. Bit Stuffing\n");
    printf("Select Method: ");
    if (scanf("%d", &choice) != 1 || choice < 1 || choice > 3)
        return 1;

    getchar();

    printf("Enter raw data string: ");
    if (!fgets(d, sizeof(d), stdin))
        return 1;

    d[strcspn(d, "\n")] = '\0';

    if (choice == 3) {
        for (int i = 0; d[i]; i++) {
            if (d[i] != '0' && d[i] != '1') {
                printf("Enter binary data only for bit stuffing.\n");
                return 1;
            }
        }
    }

    framing(choice, d, f);

    snprintf(msg, sizeof(msg), "%d|%s\n", choice, f);

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("Socket failed");
        return 1;
    }

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(PORT);
    a.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(s, (struct sockaddr *)&a, sizeof(a)) < 0) {
        perror("Connection failed");
        close(s);
        return 1;
    }

    int n = strlen(msg), sent = 0;

    while (sent < n) {
        int k = send(s, msg + sent, n - sent, 0);
        if (k <= 0) {
            perror("Send failed");
            close(s);
            return 1;
        }
        sent += k;
    }

    printf("Framed Data Sent: %s\n", f);

    close(s);
    return 0;
}
