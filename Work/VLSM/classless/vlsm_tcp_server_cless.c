#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080
#define BUFFER_SIZE 100000
#define MAX_SUBNETS 100

typedef struct
{
    int requiredHosts;
    int hostBits;
    int prefix;
    int originalPosition;
} Subnet;

/* Append formatted text to the response buffer. */
void add(char *out, size_t size, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    size_t used = strlen(out);
    if (used < size)
        vsnprintf(out + used, size - used, format, args);

    va_end(args);
}

/* Manual dotted-decimal IPv4 parser. */
int parseIP(const char *text, uint32_t *value)
{
    unsigned int octet[4];
    char extra;

    if (sscanf(text, "%u.%u.%u.%u%c",
               &octet[0], &octet[1], &octet[2], &octet[3],
               &extra) != 4)
        return 0;

    for (int i = 0; i < 4; i++)
        if (octet[i] > 255)
            return 0;

    *value = ((uint32_t)octet[0] << 24) |
             ((uint32_t)octet[1] << 16) |
             ((uint32_t)octet[2] << 8)  |
             (uint32_t)octet[3];

    return 1;
}

/* Accept either a plain IPv4 address (classful default) or IP/prefix (CIDR). */
int parseAddressAndPrefix(char *input, uint32_t *ip, int *prefix,
                          int *cidrWasProvided)
{
    char addressPart[INET_ADDRSTRLEN];
    char *slash = strchr(input, '/');

    *cidrWasProvided = (slash != NULL);

    if (slash != NULL)
    {
        size_t length = (size_t)(slash - input);
        if (length == 0 || length >= sizeof(addressPart))
            return 0;

        memcpy(addressPart, input, length);
        addressPart[length] = '\0';

        char *end;
        long value = strtol(slash + 1, &end, 10);
        if (*(slash + 1) == '\0' || *end != '\0' || value < 0 || value > 30)
            return 0;

        *prefix = (int)value;
    }
    else
    {
        if (strlen(input) >= sizeof(addressPart))
            return 0;
        strcpy(addressPart, input);
    }

    return parseIP(addressPart, ip);
}

/* Manual integer-to-dotted-decimal conversion. */
void ipToText(uint32_t value, char *out)
{
    unsigned int a = (value >> 24) & 255;
    unsigned int b = (value >> 16) & 255;
    unsigned int c = (value >> 8) & 255;
    unsigned int d = value & 255;

    sprintf(out, "%u.%u.%u.%u", a, b, c, d);
}

/* Manual binary conversion using an array; no itoa() or inet_ntop(). */
void toBinary32(uint32_t value, char *out)
{
    int p = 0;

    for (int bit = 31; bit >= 0; bit--)
    {
        out[p++] = ((value >> bit) & 1U) ? '1' : '0';

        if (bit == 24 || bit == 16 || bit == 8)
            out[p++] = '.';
    }

    out[p] = '\0';
}

/* Print exactly 'bits' binary digits of a number. */
void toBinaryBits(unsigned int value, int bits, char *out)
{
    int p = 0;

    for (int i = bits - 1; i >= 0; i--)
        out[p++] = ((value >> i) & 1U) ? '1' : '0';

    out[p] = '\0';
}

/* Find minimum h such that 2^h - 2 >= required usable hosts. */
int calculateHostBits(int required)
{
    int h = 0;
    uint64_t addresses = 1;

    while (addresses < (uint64_t)required + 2)
    {
        addresses = addresses * 2;
        h++;
    }

    return h;
}

/* Sort subnets in descending host requirement (largest first). */
void sortSubnets(Subnet subnet[], int count)
{
    for (int i = 0; i < count - 1; i++)
    {
        for (int j = 0; j < count - i - 1; j++)
        {
            if (subnet[j].requiredHosts < subnet[j + 1].requiredHosts)
            {
                Subnet temp = subnet[j];
                subnet[j] = subnet[j + 1];
                subnet[j + 1] = temp;
            }
        }
    }
}

void calculateVLSM(char *ipText, int count, int hosts[],
                   char *result, size_t resultSize)
{
    result[0] = '\0';

    uint32_t ip;
    int suppliedPrefix = 0;
    int cidrWasProvided = 0;

    if (!parseAddressAndPrefix(ipText, &ip, &suppliedPrefix,
                               &cidrWasProvided))
    {
        add(result, resultSize,
            "Invalid address. Use IPv4 or IPv4/prefix (prefix 0-30).\n");
        return;
    }

    if (count < 1 || count > MAX_SUBNETS)
    {
        add(result, resultSize, "Invalid subnet count.\n");
        return;
    }

    int firstOctet = (ip >> 24) & 255;
    int classfulPrefix;
    char className[20];

    /* Identify class only to choose a default when CIDR is omitted. */
    if (firstOctet >= 1 && firstOctet <= 126)
    {
        classfulPrefix = 8;
        strcpy(className, "Class A");
    }
    else if (firstOctet >= 128 && firstOctet <= 191)
    {
        classfulPrefix = 16;
        strcpy(className, "Class B");
    }
    else if (firstOctet >= 192 && firstOctet <= 223)
    {
        classfulPrefix = 24;
        strcpy(className, "Class C");
    }
    else
    {
        add(result, resultSize,
            "Class D/E or reserved IPv4 address is not supported.\n");
        return;
    }

    /* CIDR prefix wins; otherwise use the traditional classful default. */
    int originalPrefix = cidrWasProvided ? suppliedPrefix : classfulPrefix;
    int originalHostBits = 32 - originalPrefix;

    if (originalHostBits < 2)
    {
        add(result, resultSize,
            "Prefix /31 or /32 cannot provide conventional usable host ranges.\n");
        return;
    }

    uint32_t defaultMask = (originalPrefix == 0) ? 0U :
                           (uint32_t)(0xFFFFFFFFULL << originalHostBits);

    uint32_t network = ip & defaultMask;
    uint64_t totalNetworkAddresses = 1ULL << originalHostBits;
    uint64_t currentOffset = 0;

    char networkText[20], inputBinary[40], networkBinary[40];
    char maskText[20], maskBinary[40];

    ipToText(network, networkText);
    toBinary32(ip, inputBinary);
    toBinary32(network, networkBinary);
    ipToText(defaultMask, maskText);
    toBinary32(defaultMask, maskBinary);

    Subnet subnet[MAX_SUBNETS];

    for (int i = 0; i < count; i++)
    {
        if (hosts[i] <= 0)
        {
            add(result, resultSize, "Host requirements must be positive.\n");
            return;
        }

        subnet[i].requiredHosts = hosts[i];
        subnet[i].hostBits = calculateHostBits(hosts[i]);
        subnet[i].prefix = 32 - subnet[i].hostBits;
        subnet[i].originalPosition = i + 1;

        if (subnet[i].hostBits > originalHostBits)
        {
            add(result, resultSize,
                "A requested subnet is larger than the supplied/original network.\n");
            return;
        }
    }

    sortSubnets(subnet, count);

    add(result, resultSize,
        "\n========== VLSM USING TCP CLIENT-SERVER ==========\n");

    add(result, resultSize, "Input IP Address       : %s\n", ipText);
    add(result, resultSize, "IP Class               : %s\n", className);
    add(result, resultSize, "Addressing Mode        : %s\n",
        cidrWasProvided ? "Classless (CIDR supplied)" : "Classful (default prefix)");
    add(result, resultSize, "Original Prefix        : /%d\n", originalPrefix);
    add(result, resultSize, "Original Host Bits     : %d\n", originalHostBits);
    add(result, resultSize, "Original Subnet Mask   : %s\n", maskText);
    add(result, resultSize, "Original Network ID    : %s\n", networkText);

    add(result, resultSize, "\n---------- BINARY CONVERSION ----------\n");
    add(result, resultSize, "Input IP in binary     : %s\n", inputBinary);
    add(result, resultSize, "Network ID in binary   : %s\n", networkBinary);
    add(result, resultSize, "Default mask in binary : %s\n", maskBinary);

    add(result, resultSize,
        "\n---------- VLSM CALCULATION ----------\n");
    add(result, resultSize,
        "Formula: 2^h - 2 >= required usable hosts\n");
    add(result, resultSize,
        "Reason: 2 addresses are reserved (network and broadcast).\n");
    add(result, resultSize,
        "Host bits h are selected separately for every subnet.\n");
    add(result, resultSize,
        "Borrowed bits = original host bits - required host bits.\n");
    add(result, resultSize,
        "For CIDR input, original host bits = 32 - supplied prefix.\n");
    add(result, resultSize,
        "Without CIDR, original prefix is selected from the IP class.\n");
    add(result, resultSize,
        "New prefix = 32 - required host bits.\n");
    add(result, resultSize,
        "Subnets are allocated from largest host requirement to smallest.\n");

    add(result, resultSize,
        "\n---------- SORTED HOST REQUIREMENTS ----------\n");

    for (int i = 0; i < count; i++)
    {
        uint64_t addresses = 1ULL << subnet[i].hostBits;
        int borrowed = originalHostBits - subnet[i].hostBits;

        add(result, resultSize,
            "Subnet %d (entered as subnet %d): hosts=%d, "
            "2^%d - 2 = %llu usable, host bits=%d, "
            "borrowed bits=%d, prefix=/%d\n",
            i + 1, subnet[i].originalPosition,
            subnet[i].requiredHosts,
            subnet[i].hostBits,
            addresses - 2,
            subnet[i].hostBits,
            borrowed,
            subnet[i].prefix);
    }

    add(result, resultSize,
        "\n---------- BINARY SUBNET ALLOCATION ----------\n");
    add(result, resultSize,
        "Subnet ID bits are the borrowed bits, shown from left to right.\n");
    add(result, resultSize,
        "For a Class C /24: 0, 10, 110, 1110 ... can identify "
        "successive variable-size blocks.\n");

    for (int i = 0; i < count; i++)
    {
        int h = subnet[i].hostBits;
        int borrowed = originalHostBits - h;

        uint64_t blockSize = 1ULL << h;
        uint64_t usable = blockSize - 2;

        if (currentOffset + blockSize > totalNetworkAddresses)
        {
            add(result, resultSize,
                "\nERROR: Address space exhausted. These host requirements "
                "do not fit in the original %s network.\n", className);
            return;
        }

        uint32_t subnetNetwork = network + (uint32_t)currentOffset;
        uint32_t broadcast = subnetNetwork + (uint32_t)(blockSize - 1);
        uint32_t firstUsable = subnetNetwork + 1;
        uint32_t lastUsable = broadcast - 1;

        uint32_t subnetMask =
            (uint32_t)(0xFFFFFFFFULL << h);

        uint64_t subnetNumber = currentOffset >> h;

        char subnetId[40] = "";
        char subnetNetworkText[20], firstText[20], lastText[20];
        char broadcastText[20], subnetMaskText[20];
        char subnetNetworkBinary[40], broadcastBinary[40];
        char subnetMaskBinary[40];

        toBinaryBits((unsigned int)subnetNumber, borrowed, subnetId);

        ipToText(subnetNetwork, subnetNetworkText);
        ipToText(firstUsable, firstText);
        ipToText(lastUsable, lastText);
        ipToText(broadcast, broadcastText);
        ipToText(subnetMask, subnetMaskText);

        toBinary32(subnetNetwork, subnetNetworkBinary);
        toBinary32(broadcast, broadcastBinary);
        toBinary32(subnetMask, subnetMaskBinary);

        add(result, resultSize,
            "\n============================================\n");
        add(result, resultSize,
            "Subnet allocation %d (original input subnet %d)\n",
            i + 1, subnet[i].originalPosition);

        add(result, resultSize,
            "Required usable hosts : %d\n",
            subnet[i].requiredHosts);
        add(result, resultSize,
            "Calculation           : 2^%d - 2 = %llu\n",
            h, usable);
        add(result, resultSize,
            "Host bits required    : %d\n", h);
        add(result, resultSize,
            "Borrowed bits         : %d - %d = %d\n",
            originalHostBits, h, borrowed);
        add(result, resultSize,
            "New prefix            : /%d\n", subnet[i].prefix);
        add(result, resultSize,
            "Subnet ID (binary)    : %s\n",
            borrowed == 0 ? "(no borrowed bits)" : subnetId);

        add(result, resultSize,
            "Subnet mask           : %s\n", subnetMaskText);
        add(result, resultSize,
            "Subnet mask binary    : %s\n", subnetMaskBinary);
        add(result, resultSize,
            "Network ID            : %s\n", subnetNetworkText);
        add(result, resultSize,
            "Network ID binary     : %s\n", subnetNetworkBinary);
        add(result, resultSize,
            "First usable IP       : %s\n", firstText);
        add(result, resultSize,
            "Last usable IP        : %s\n", lastText);
        add(result, resultSize,
            "Broadcast address     : %s\n", broadcastText);
        add(result, resultSize,
            "Broadcast binary      : %s\n", broadcastBinary);
        add(result, resultSize,
            "Total addresses       : %llu\n", blockSize);
        add(result, resultSize,
            "Usable hosts          : %llu\n", usable);

        currentOffset += blockSize;
    }

    add(result, resultSize,
        "\n========== VLSM ALLOCATION COMPLETE ==========\n");

    add(result, resultSize,
        "Total addresses used  : %llu\n", currentOffset);
    add(result, resultSize,
        "Addresses remaining   : %llu\n",
        totalNetworkAddresses - currentOffset);
}

int main()
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddress, clientAddress;
    socklen_t clientLength = sizeof(clientAddress);

    char request[2000];
    char ip[32]; /* enough for IPv4 plus /prefix, e.g. 255.255.255.255/30 */
    char result[BUFFER_SIZE];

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
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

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

    printf("VLSM TCP Server listening on port %d...\n", PORT);

    while (1)
    {
        clientSocket = accept(serverSocket,
                              (struct sockaddr *)&clientAddress,
                              &clientLength);

        if (clientSocket < 0)
        {
            perror("Accept failed");
            continue;
        }

        size_t received = 0;
        int n;

        while ((n = recv(clientSocket,
                         request + received,
                         sizeof(request) - received - 1, 0)) > 0)
        {
            received += (size_t)n;

            if (received >= sizeof(request) - 1)
                break;
        }

        request[received] = '\0';

        int count;
        int hosts[MAX_SUBNETS];
        int parsed = 0;

        char *token = strtok(request, " \t\r\n");

        if (token != NULL)
        {
            strncpy(ip, token, sizeof(ip) - 1);
            ip[sizeof(ip) - 1] = '\0';
            parsed++;
        }

        token = strtok(NULL, " \t\r\n");

        if (token != NULL)
        {
            count = atoi(token);
            parsed++;
        }

        if (parsed == 2 && count >= 1 && count <= MAX_SUBNETS)
        {
            int valid = 1;

            for (int i = 0; i < count; i++)
            {
                token = strtok(NULL, " \t\r\n");

                if (token == NULL)
                {
                    valid = 0;
                    break;
                }

                hosts[i] = atoi(token);

                if (hosts[i] <= 0)
                {
                    valid = 0;
                    break;
                }
            }

            if (!valid || strtok(NULL, " \t\r\n") != NULL)
            {
                strcpy(result,
                       "Invalid request. Send IP, subnet count, "
                       "and one host requirement per subnet.\n");
            }
            else
            {
                printf("\nClient requested VLSM for %s\n", ip);
                calculateVLSM(ip, count, hosts,
                              result, sizeof(result));
            }
        }
        else
        {
            strcpy(result, "Invalid request format.\n");
        }

        size_t total = strlen(result);
        size_t sent = 0;

        while (sent < total)
        {
            int s = send(clientSocket, result + sent,
                         total - sent, 0);

            if (s <= 0)
                break;

            sent += (size_t)s;
        }

        close(clientSocket);
        printf("VLSM result sent to client.\n");
    }

    close(serverSocket);
    return 0;
}
