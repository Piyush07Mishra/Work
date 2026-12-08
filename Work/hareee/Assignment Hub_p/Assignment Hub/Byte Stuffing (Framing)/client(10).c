#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main() {
    int s, j = 0;
    char d[100], f[200];
    struct sockaddr_in a;

    printf("Enter data: ");
    fgets(d, sizeof(d), stdin);
    d[strcspn(d, "\n")] = '\0';

    f[j++] = 'F';

    for (int i = 0; d[i] != '\0'; i++) {
        if (d[i] == 'F' || d[i] == 'E')
            f[j++] = 'E';

        f[j++] = d[i];
    }

    f[j++] = 'F';
    f[j] = '\0';

    printf("Stuffed data: %s\n", f);

    s = socket(AF_INET, SOCK_STREAM, 0);

    a.sin_family = AF_INET;
    a.sin_port = htons(8001);
    a.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(s, (struct sockaddr *)&a, sizeof(a));
    send(s, f, strlen(f), 0);

    close(s);
    return 0;
}
