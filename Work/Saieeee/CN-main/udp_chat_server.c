#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 9000
#define MAX_CLIENTS 100
#define NAME_LEN 32
#define MSG_LEN 1024
#define HISTORY_FILE "chat_history.txt"

typedef struct {
    struct sockaddr_in addr;
    char username[NAME_LEN];
    int active;
} Client;

static Client clients[MAX_CLIENTS];
static int server_fd = -1;

static int same_addr(const struct sockaddr_in *a, const struct sockaddr_in *b) {
    return a->sin_family == b->sin_family && a->sin_port == b->sin_port &&
           a->sin_addr.s_addr == b->sin_addr.s_addr;
}

static int find_addr(const struct sockaddr_in *addr) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i].active && same_addr(&clients[i].addr, addr)) return i;
    return -1;
}

static int find_name(const char *name) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i].active && strcmp(clients[i].username, name) == 0) return i;
    return -1;
}

static void send_text(const struct sockaddr_in *to, const char *text) {
    (void)sendto(server_fd, text, strlen(text), 0,
                 (const struct sockaddr *)to, sizeof(*to));
}

static void broadcast(const char *text) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i].active) send_text(&clients[i].addr, text);
}

static void save_history(const char *line) {
    FILE *fp = fopen(HISTORY_FILE, "a");
    if (!fp) {
        perror("Could not open history file");
        return;
    }
    fprintf(fp, "%s\n", line);
    fclose(fp);
}

/* History format: G|sender|message or P|sender|recipient|message */
static void send_history(int client_index) {
    char line[MSG_LEN + 128];
    send_text(&clients[client_index].addr, "HISTORY_BEGIN");
    FILE *fp = fopen(HISTORY_FILE, "r");
    if (fp) {
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\r\n")] = '\0';
            if (line[0] == 'G' && line[1] == '|') {
                char copy[sizeof(line)];
                snprintf(copy, sizeof(copy), "%s", line);
                char *saveptr = NULL;
                strtok_r(copy, "|", &saveptr); /* G */
                char *sender = strtok_r(NULL, "|", &saveptr);
                if (sender) {
                    char out[MSG_LEN + 128];
                    snprintf(out, sizeof(out), "HISTORY %s", line + 2);
                    send_text(&clients[client_index].addr, out);
                }
            } else if (line[0] == 'P' && line[1] == '|') {
                char copy[sizeof(line)];
                snprintf(copy, sizeof(copy), "%s", line);
                char *saveptr = NULL;
                strtok_r(copy, "|", &saveptr); /* P */
                char *sender = strtok_r(NULL, "|", &saveptr);
                char *recipient = strtok_r(NULL, "|", &saveptr);
                if (sender && recipient &&
                    (strcmp(sender, clients[client_index].username) == 0 ||
                     strcmp(recipient, clients[client_index].username) == 0)) {
                    char out[MSG_LEN + 128];
                    snprintf(out, sizeof(out), "HISTORY [Private] %s", line + 2);
                    send_text(&clients[client_index].addr, out);
                }
            }
        }
        fclose(fp);
    }
    send_text(&clients[client_index].addr, "HISTORY_END");
}

static void remove_client(int idx, int announce) {
    if (idx < 0 || !clients[idx].active) return;
    char notice[128];
    snprintf(notice, sizeof(notice), "NOTICE %s left the chat.", clients[idx].username);
    clients[idx].active = 0;
    if (announce) broadcast(notice);
}

int main(void) {
    struct sockaddr_in server_addr;
    memset(clients, 0, sizeof(clients));

    server_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind"); close(server_fd); return 1;
    }

    printf("UDP group + private chat server listening on port %d.\n", PORT);
    printf("Persistent history file: %s\n", HISTORY_FILE);
    printf("Press Ctrl+C to stop the server.\n");

    for (;;) {
        char buffer[MSG_LEN + 1];
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        ssize_t n = recvfrom(server_fd, buffer, MSG_LEN, 0,
                             (struct sockaddr *)&client_addr, &addr_len);
        if (n < 0) { if (errno == EINTR) continue; perror("recvfrom"); continue; }
        buffer[n] = '\0';

        if (strncmp(buffer, "JOIN ", 5) == 0) {
            char name[NAME_LEN];
            snprintf(name, sizeof(name), "%s", buffer + 5);
            name[strcspn(name, "\r\n")] = '\0';
            if (name[0] == '\0' || strchr(name, '|') || strchr(name, ' ')) {
                send_text(&client_addr, "ERROR Username must be 1-31 characters without spaces or |.");
                continue;
            }
            int existing_addr = find_addr(&client_addr);
            int existing_name = find_name(name);
            if (existing_name >= 0 && existing_name != existing_addr) {
                send_text(&client_addr, "ERROR Username is already in use.");
                continue;
            }
            int idx = existing_addr;
            if (idx < 0) {
                for (int i = 0; i < MAX_CLIENTS; i++) if (!clients[i].active) { idx = i; break; }
            }
            if (idx < 0) { send_text(&client_addr, "ERROR Server is full."); continue; }
            clients[idx].addr = client_addr;
            snprintf(clients[idx].username, sizeof(clients[idx].username), "%s", name);
            clients[idx].active = 1;
            send_text(&client_addr, "OK Welcome to the UDP chat.");
            send_history(idx);
            char notice[128];
            snprintf(notice, sizeof(notice), "NOTICE %s joined the chat.", name);
            broadcast(notice);
            printf("%s joined (%s:%d)\n", name, inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
            continue;
        }

        int idx = find_addr(&client_addr);
        if (idx < 0) { send_text(&client_addr, "ERROR Please join first by restarting the client."); continue; }

        if (strcmp(buffer, "/quit") == 0) {
            remove_client(idx, 1);
            send_text(&client_addr, "BYE You left the chat.");
            printf("A client left the chat.\n");
        } else if (strcmp(buffer, "/history") == 0) {
            send_history(idx);
        } else if (strncmp(buffer, "/all ", 5) == 0) {
            const char *message = buffer + 5;
            if (*message == '\0') { send_text(&client_addr, "ERROR Message cannot be empty."); continue; }
            char packet[MSG_LEN + 128];
            snprintf(packet, sizeof(packet), "GROUP %s: %s", clients[idx].username, message);
            char saved[MSG_LEN + 128];
            snprintf(saved, sizeof(saved), "G|%s|%s", clients[idx].username, message);
            save_history(saved);
            broadcast(packet);
            printf("%s\n", packet + 6);
        } else if (strncmp(buffer, "/msg ", 5) == 0) {
            char copy[MSG_LEN + 1];
            snprintf(copy, sizeof(copy), "%s", buffer + 5);
            char *space = strchr(copy, ' ');
            if (!space) { send_text(&client_addr, "ERROR Usage: /msg username message"); continue; }
            *space = '\0';
            char *recipient_name = copy;
            char *message = space + 1;
            if (*recipient_name == '\0' || *message == '\0') { send_text(&client_addr, "ERROR Usage: /msg username message"); continue; }
            int recipient_idx = find_name(recipient_name);
            char saved[MSG_LEN + 128];
            snprintf(saved, sizeof(saved), "P|%s|%s|%s", clients[idx].username, recipient_name, message);
            save_history(saved);
            if (recipient_idx >= 0) {
                char packet[MSG_LEN + 128];
                snprintf(packet, sizeof(packet), "PRIVATE from %s: %s", clients[idx].username, message);
                send_text(&clients[recipient_idx].addr, packet);
            }
            char confirmation[MSG_LEN + 128];
            snprintf(confirmation, sizeof(confirmation), "SENT to %s: %s", recipient_name, message);
            send_text(&client_addr, confirmation);
            if (recipient_idx < 0) {
                send_text(&client_addr, "NOTICE Recipient is offline; message saved for their history.");
            }
            printf("Private message %s -> %s\n", clients[idx].username, recipient_name);
        } else {
            send_text(&client_addr, "ERROR Commands: /all message | /msg username message | /history | /quit");
        }
    }
    close(server_fd);
    return 0;
}
