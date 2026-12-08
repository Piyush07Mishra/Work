
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main() {
    int s, c;
    struct sockaddr_in a;
    char b[2048];
    int n = 0;
    char ch;

    s = socket(AF_INET, SOCK_STREAM, 0);

    a.sin_family = AF_INET;
    a.sin_port = htons(8000);
    a.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&a, sizeof(a));
    listen(s, 5);

    printf("Waiting for client...\n");
    c = accept(s, NULL, NULL);

    while (recv(c, &ch, 1, 0) > 0 && ch != '\n') {
        if (n < sizeof(b) - 1)
            b[n++] = ch;
    }
    b[n] = '\0';

    char *p = strchr(b, ':');

    if (p != NULL) {
        *p = '\0';
        int len = atoi(b);
        char *d = p + 1;

        printf("Received frame: %s:%s\n", b, d);
        printf("Declared byte count: %d\n", len);
        printf("Received data: %s\n", d);

        if ((int)strlen(d) == len)
            printf("Byte count is valid.\n");
        else
            printf("Byte count mismatch.\n");
    }

    close(c);
    close(s);
    return 0;
}
