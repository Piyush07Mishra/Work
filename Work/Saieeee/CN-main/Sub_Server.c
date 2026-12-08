
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MAX_SUBNETS 50
#define PORT 8080
#define RESULT_SIZE 65536

struct Request
{
    int a, b, c, d;
    int parentPrefix;
    int n;
    int hosts[MAX_SUBNETS];
};

struct Response
{
    int status;
    char message[RESULT_SIZE];
};

struct Subnet
{
    int hosts;
    int prefix;
    uint64_t blockSize;
    uint32_t network;
    uint32_t broadcast;
    int originalNumber;
};

/* Receive all bytes over TCP */
int recv_all(int socket, void *buffer, size_t length)
{
    size_t received = 0;

    while (received < length)
    {
        ssize_t bytes = recv(socket,
                             (char *)buffer + received,
                             length - received, 0);

        if (bytes <= 0)
            return -1;

        received += bytes;
    }

    return 0;
}

/* Send all bytes over TCP */
int send_all(int socket, const void *buffer, size_t length)
{
    size_t sent = 0;

    while (sent < length)
    {
        ssize_t bytes = send(socket,
                             (const char *)buffer + sent,
                             length - sent, 0);

        if (bytes <= 0)
            return -1;

        sent += bytes;
    }

    return 0;
}

/* Append formatted output to the response */
void appendf(struct Response *r, const char *format, ...)
{
    size_t used = strlen(r->message);

    if (used >= sizeof(r->message) - 1)
        return;

    va_list args;
    va_start(args, format);

    vsnprintf(r->message + used,
              sizeof(r->message) - used,
              format, args);

    va_end(args);
}

/* Convert IPv4 address to a 32-bit integer */
uint32_t ipToInt(int a, int b, int c, int d)
{
    return ((uint32_t)a << 24) |
           ((uint32_t)b << 16) |
           ((uint32_t)c << 8) |
           (uint32_t)d;
}

/* Format a 32-bit integer as an IPv4 address */
void formatIP(uint32_t ip, char *buffer, size_t size)
{
    snprintf(buffer, size, "%u.%u.%u.%u",
             (unsigned)((ip >> 24) & 255),
             (unsigned)((ip >> 16) & 255),
             (unsigned)((ip >> 8) & 255),
             (unsigned)(ip & 255));
}

/* Append an IP address to the response */
void appendIP(struct Response *r, uint32_t ip)
{
    char buffer[16];
    formatIP(ip, buffer, sizeof(buffer));
    appendf(r, "%s", buffer);
}

/* Original subnet calculation logic */
void calculateSubnet(struct Subnet *s)
{
    uint64_t block = 1;
    int bits = 0;

    while (block < (uint64_t)s->hosts + 2)
    {
        block *= 2;
        bits++;
    }

    s->blockSize = block;
    s->prefix = 32 - bits;
}

/* Original sorting logic */
void sortSubnets(struct Subnet s[], int n)
{
    int i, j;

    for (i = 0; i < n - 1; i++)
    {
        for (j = 0; j < n - i - 1; j++)
        {
            if (s[j].hosts < s[j + 1].hosts)
            {
                struct Subnet temp = s[j];
                s[j] = s[j + 1];
                s[j + 1] = temp;
            }
        }
    }
}

/* Perform the original VLSM allocation */
void calculateVLSM(struct Request *req, struct Response *res)
{
    int a = req->a;
    int b = req->b;
    int c = req->c;
    int d = req->d;
    int parentPrefix = req->parentPrefix;
    int n = req->n;
    int i, remainingBits;

    uint32_t inputIP, networkStart;
    uint64_t parentSize, networkEnd, cursor;

    struct Subnet subnet[MAX_SUBNETS];

    res->status = 0;
    res->message[0] = '\0';

    /* Validate the received request */
    if (a < 0 || a > 255 ||
        b < 0 || b > 255 ||
        c < 0 || c > 255 ||
        d < 0 || d > 255 ||
        parentPrefix < 0 || parentPrefix > 32)
    {
        res->status = 1;
        appendf(res, "Invalid IP address or prefix.\n");
        return;
    }

    if (n < 1 || n > MAX_SUBNETS)
    {
        res->status = 1;
        appendf(res, "Number of subnets must be between 1 and %d.\n",
                MAX_SUBNETS);
        return;
    }

    for (i = 0; i < n; i++)
    {
        if (req->hosts[i] < 1)
        {
            res->status = 1;
            appendf(res,
                    "Host requirement must be a positive integer.\n");
            return;
        }

        subnet[i].hosts = req->hosts[i];
        subnet[i].originalNumber = i + 1;
        calculateSubnet(&subnet[i]);
    }

    inputIP = ipToInt(a, b, c, d);

    /* Original parent network calculation */
    uint32_t parentMask;

    if (parentPrefix == 0)
        parentMask = 0;
    else
        parentMask = 0xFFFFFFFFu << (32 - parentPrefix);

    networkStart = inputIP & parentMask;

    parentSize = 1ULL << (32 - parentPrefix);
    networkEnd = (uint64_t)networkStart + parentSize - 1;

    /* Allocate largest subnet first */
    sortSubnets(subnet, n);

    appendf(res, "\n========== VLSM ALLOCATION ==========\n");
    appendf(res, "Input network: ");
    appendIP(res, inputIP);
    appendf(res, "/%d\n", parentPrefix);

    appendf(res, "Actual parent network: ");
    appendIP(res, networkStart);
    appendf(res, "/%d\n", parentPrefix);

    appendf(res,
            "\nSubnet requirements sorted from largest to smallest:\n");

    cursor = networkStart;

    for (i = 0; i < n; i++)
    {
        uint64_t block = subnet[i].blockSize;

        /* Original parent-network capacity check */
        if (cursor + block - 1 > networkEnd)
        {
            res->status = 1;
            appendf(res,
                    "\nERROR: Not enough IP addresses for all subnets.\n");
            return;
        }

        /* Original subnet allocation */
        subnet[i].network = (uint32_t)cursor;
        subnet[i].broadcast = (uint32_t)(cursor + block - 1);

        appendf(res, "\n-------------------------------------\n");
        appendf(res, "Subnet originally entered: %d\n",
                subnet[i].originalNumber);
        appendf(res, "Required hosts: %d\n", subnet[i].hosts);
        appendf(res, "Total addresses allocated: %llu\n",
                (unsigned long long)block);
        appendf(res, "Prefix: /%d\n", subnet[i].prefix);

        /* Original subnet mask calculation */
        remainingBits = subnet[i].prefix;

        uint32_t mask;

        if (remainingBits == 0)
            mask = 0;
        else
            mask = 0xFFFFFFFFu << (32 - remainingBits);

        appendf(res, "Subnet mask: ");
        appendIP(res, mask);
        appendf(res, "\n");

        appendf(res, "Network address: ");
        appendIP(res, subnet[i].network);
        appendf(res, "\n");

        appendf(res, "Broadcast address: ");
        appendIP(res, subnet[i].broadcast);
        appendf(res, "\n");

        if (subnet[i].prefix <= 30)
        {
            appendf(res, "First usable IP: ");
            appendIP(res, subnet[i].network + 1);
            appendf(res, "\n");

            appendf(res, "Last usable IP: ");
            appendIP(res, subnet[i].broadcast - 1);
            appendf(res, "\n");

            appendf(res, "Usable hosts: %llu\n",
                    (unsigned long long)(block - 2));
        }
        else
        {
            appendf(res, "Traditional usable host range: none\n");
            appendf(res,
                    "Note: /31 and /32 have special addressing rules.\n");
        }

        cursor += block;
    }

    appendf(res, "\n========== ALLOCATION COMPLETE ==========\n");

    appendf(res, "Parent network ends at: ");
    appendIP(res, (uint32_t)networkEnd);
    appendf(res, "\n");

    appendf(res, "Next unallocated address: ");

    if (cursor <= networkEnd)
        appendIP(res, (uint32_t)cursor);
    else
        appendf(res,
                "No address remaining inside the parent network");

    appendf(res, "\n");
}

int main(void)
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddress;

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    int option = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               &option, sizeof(option));

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);
    serverAddress.sin_port = htons(PORT);

    if (bind(serverSocket, (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        return 1;
    }

    if (listen(serverSocket, 5) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        return 1;
    }

    printf("VLSM TCP server listening on port %d...\n", PORT);

    while (1)
    {
        clientSocket = accept(serverSocket, NULL, NULL);

        if (clientSocket < 0)
        {
            perror("Accept failed");
            continue;
        }

        printf("Client connected.\n");

        struct Request request;
        struct Response response;

        if (recv_all(clientSocket, &request, sizeof(request)) == 0)
        {
            calculateVLSM(&request, &response);

            if (send_all(clientSocket, &response,
                         sizeof(response)) < 0)
            {
                perror("Sending response failed");
            }
            else
            {
                printf("VLSM result sent to client.\n");
            }
        }
        else
        {
            printf("Failed to receive client request.\n");
        }

        close(clientSocket);
        printf("Client disconnected. Waiting for another client...\n");
    }

    close(serverSocket);
    return 0;
}

