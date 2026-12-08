#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

int main() {
    int s, c, n, j = 0;
    char f[200], d[200];
    struct sockaddr_in a;

    s = socket(AF_INET, SOCK_STREAM, 0);

    a.sin_family = AF_INET;
    a.sin_port = htons(8001);
    a.sin_addr.s_addr = INADDR_ANY;

    bind(s, (struct sockaddr *)&a, sizeof(a));
    listen(s, 1);
    c = accept(s, NULL, NULL);

    n = recv(c, f, sizeof(f) - 1, 0);
    f[n] = '\0';

    for (int i = 1; i < n - 1; i++) {
        if (f[i] == 'E')
            i++;

        d[j++] = f[i];
    }

    d[j] = '\0';

    printf("Received frame: %s\n", f);
    printf("Original data: %s\n", d);

    close(c);
    close(s);
    return 0;
}
