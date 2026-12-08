#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main() {
    int s;
    struct sockaddr_in a;
    char d[1000], f[1100];

    printf("Enter data: ");
    if (fgets(d, sizeof(d), stdin) == NULL)
        return 1;

    d[strcspn(d, "\n")] = '\0';

    sprintf(f, "%zu:%s\n", strlen(d), d);

    s = socket(AF_INET, SOCK_STREAM, 0);

    a.sin_family = AF_INET;
    a.sin_port = htons(8000);
    a.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(s, (struct sockaddr *)&a, sizeof(a)) < 0) {
        perror("connect");
        close(s);
        return 1;
    }

    send(s, f, strlen(f), 0);
    printf("Sent frame: %s", f);

    close(s);
    return 0;
}
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int main() {
    int s;
    struct sockaddr_in a;
    char d[1000], f[1100];

    printf("Enter data: ");
    if (fgets(d, sizeof(d), stdin) == NULL)
        return 1;

    d[strcspn(d, "\n")] = '\0';

    sprintf(f, "%zu:%s\n", strlen(d), d);

    s = socket(AF_INET, SOCK_STREAM, 0);

    a.sin_family = AF_INET;
    a.sin_port = htons(8000);
    a.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(s, (struct sockaddr *)&a, sizeof(a)) < 0) {
        perror("connect");
        close(s);
        return 1;
    }

    send(s, f, strlen(f), 0);
    printf("Sent frame: %s", f);

    close(s);
    return 0;
}
