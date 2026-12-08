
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

// Append output to result buffer
void add(char *buffer, size_t size, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    size_t len = strlen(buffer);

    if (len < size)
        vsnprintf(buffer + len, size - len, format, args);

    va_end(args);
}

// Convert 32-bit IP number into dotted decimal
void numberToIP(uint32_t ip, char *result)
{
    struct in_addr address;
    address.s_addr = htonl(ip);
    inet_ntop(AF_INET, &address, result, INET_ADDRSTRLEN);
}

// Find minimum bits required to create requested subnets
int findBorrowedBits(int required)
{
    int bits = 0;
    unsigned int count = 1;

    while (count < (unsigned int)required)
    {
        bits++;
        count *= 2;
    }

    return bits;
}

// Perform fixed-length subnetting
void calculateSubnet(char *ip, int required,
                     char *result, size_t resultSize)
{
    struct in_addr address;

    result[0] = '\0';

    // Validate IP address
    if (inet_pton(AF_INET, ip, &address) != 1)
    {
        add(result, resultSize, "Invalid IPv4 address!\n");
        return;
    }

    if (required < 1 || required > 1024)
    {
        add(result, resultSize,
            "Enter required subnet count between 1 and 1024.\n");
        return;
    }

    // Convert IP to host byte order
    uint32_t ipNumber = ntohl(address.s_addr);

    int first = (ipNumber >> 24) & 255;

    int networkBits, hostBits;
    char className[20];
    char classRange[30];

    // Identify IP class
    if (first >= 1 && first <= 126)
    {
        strcpy(className, "Class A");
        strcpy(classRange, "1 - 126");
        networkBits = 8;
        hostBits = 24;
    }
    else if (first >= 128 && first <= 191)
    {
        strcpy(className, "Class B");
        strcpy(classRange, "128 - 191");
        networkBits = 16;
        hostBits = 16;
    }
    else if (first >= 192 && first <= 223)
    {
        strcpy(className, "Class C");
        strcpy(classRange, "192 - 223");
        networkBits = 24;
        hostBits = 8;
    }
    else
    {
        add(result, resultSize,
            "Class D, Class E or reserved address: "
            "normal classful subnetting is not supported.\n");
        return;
    }

    add(result, resultSize,
        "\n========== FIXED LENGTH SUBNETTING ==========\n");

    add(result, resultSize, "Input IP Address       : %s\n", ip);
    add(result, resultSize, "First Octet             : %d\n", first);
    add(result, resultSize, "IP Class                : %s\n", className);
    add(result, resultSize, "Class Range             : %s\n", classRange);

    add(result, resultSize,
        "Range Checking          : First octet %d lies in %s\n",
        first, classRange);

    add(result, resultSize,
        "\n---------- DEFAULT NETWORK DETAILS ----------\n");

    add(result, resultSize,
        "Default Network Bits   : %d\n", networkBits);

    add(result, resultSize,
        "Default Host Bits      : %d\n", hostBits);

    // Default classful mask
    uint32_t defaultMask =
        0xFFFFFFFFu << hostBits;

    uint32_t networkAddress =
        ipNumber & defaultMask;

    char defaultMaskIP[INET_ADDRSTRLEN];
    char networkIP[INET_ADDRSTRLEN];

    numberToIP(defaultMask, defaultMaskIP);
    numberToIP(networkAddress, networkIP);

    add(result, resultSize,
        "Default Subnet Mask    : %s\n", defaultMaskIP);

    add(result, resultSize,
        "Original Network ID    : %s\n", networkIP);

    // Find borrowed bits
    int borrowedBits = findBorrowedBits(required);

    // Keep at least 2 host bits for network/broadcast addresses
    if (borrowedBits > hostBits - 2)
    {
        add(result, resultSize,
            "\nNot enough host bits to create this many "
            "subnets with at least 2 host bits remaining.\n");
        return;
    }

    int remainingHostBits = hostBits - borrowedBits;
    int newNetworkBits = networkBits + borrowedBits;

    unsigned int totalSubnets = 1U << borrowedBits;
    unsigned int unusedSubnets = totalSubnets - required;

    // New subnet mask
    uint32_t newMask =
        0xFFFFFFFFu << remainingHostBits;

    uint32_t hostMask = ~newMask;

    char newMaskIP[INET_ADDRSTRLEN];
    char hostMaskIP[INET_ADDRSTRLEN];

    numberToIP(newMask, newMaskIP);
    numberToIP(hostMask, hostMaskIP);

    add(result, resultSize,
        "\n---------- BORROWED BIT CALCULATION ----------\n");

    add(result, resultSize,
        "Required Subnets        : %d\n", required);

    add(result, resultSize,
        "Formula                 : 2^n >= %d\n", required);

    add(result, resultSize,
        "Minimum Borrowed Bits   : %d\n", borrowedBits);

    add(result, resultSize,
        "Calculation             : 2^%d = %u\n",
        borrowedBits, totalSubnets);

    add(result, resultSize,
        "Total Generated Subnets : %u\n", totalSubnets);

    add(result, resultSize,
        "Unused Subnets          : %u\n", unusedSubnets);

    add(result, resultSize,
        "\n---------- NEW SUBNET DETAILS ----------\n");

    add(result, resultSize,
        "New Network Bits        : %d + %d = %d\n",
        networkBits, borrowedBits, newNetworkBits);

    add(result, resultSize,
        "Remaining Host Bits     : %d - %d = %d\n",
        hostBits, borrowedBits, remainingHostBits);

    add(result, resultSize,
        "New Subnet Mask         : %s\n", newMaskIP);

    add(result, resultSize,
        "Host Mask               : %s\n", hostMaskIP);

    add(result, resultSize,
        "Usable Hosts Formula    : 2^%d - 2 = %u\n",
        remainingHostBits,
        (1U << remainingHostBits) - 2);

    // Display all binary subnet IDs
    add(result, resultSize,
        "\n---------- BINARY SUBNET IDs ----------\n");

    for (unsigned int i = 0; i < totalSubnets; i++)
    {
        char binary[40];
        int pos = 0;

        for (int bit = borrowedBits - 1; bit >= 0; bit--)
        {
            binary[pos++] = ((i >> bit) & 1) ? '1' : '0';
        }

        binary[pos] = '\0';

        add(result, resultSize,
            "Subnet %u : %s\n", i + 1, binary);
    }

    // Display subnet ranges
    add(result, resultSize,
        "\n========== SUBNET TABLE ==========\n");

    add(result, resultSize,
        "Subnet | Subnet ID | Network ID | First Usable IP | "
        "Last Usable IP | Broadcast\n");

    add(result, resultSize,
        "------------------------------------------------"
        "-----------------------------------------------\n");

    for (unsigned int i = 0; i < totalSubnets; i++)
    {
        // Place subnet number in borrowed-bit position
        uint32_t subnetNetwork =
            networkAddress |
            ((uint32_t)i << remainingHostBits);

        uint32_t firstUsable = subnetNetwork + 1;
        uint32_t broadcast = subnetNetwork | hostMask;
        uint32_t lastUsable = broadcast - 1;

        char subnetID[40];
        int pos = 0;

        for (int bit = borrowedBits - 1; bit >= 0; bit--)
        {
            subnetID[pos++] =
                ((i >> bit) & 1) ? '1' : '0';
        }

        subnetID[pos] = '\0';

        char networkStr[INET_ADDRSTRLEN];
        char firstStr[INET_ADDRSTRLEN];
        char lastStr[INET_ADDRSTRLEN];
        char broadcastStr[INET_ADDRSTRLEN];

        numberToIP(subnetNetwork, networkStr);
        numberToIP(firstUsable, firstStr);
        numberToIP(lastUsable, lastStr);
        numberToIP(broadcast, broadcastStr);

        add(result, resultSize,
            "\nSubnet %u (%s)\n", i + 1, subnetID);

        add(result, resultSize,
            "Network ID       : %s\n", networkStr);

        add(result, resultSize,
            "First Usable IP  : %s\n", firstStr);

        add(result, resultSize,
            "Last Usable IP   : %s\n", lastStr);

        add(result, resultSize,
            "Broadcast Address: %s\n", broadcastStr);

        add(result, resultSize,
            "Usable IP Range  : %s - %s\n", firstStr, lastStr);

        add(result, resultSize,
            "Subnet Mask      : %s\n", newMaskIP);
    }

    add(result, resultSize,
        "\n========================================\n");
}

int main()
{
    int serverSocket, clientSocket;
    struct sockaddr_in serverAddress, clientAddress;
    socklen_t clientLength = sizeof(clientAddress);

    char request[200];
    char ip[INET_ADDRSTRLEN];
    char result[BUFFER_SIZE];
    int required;

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        perror("Socket creation failed");
        exit(1);
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    // Configure server address
    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(serverSocket, (struct sockaddr *)&serverAddress,
             sizeof(serverAddress)) < 0)
    {
        perror("Bind failed");
        close(serverSocket);
        exit(1);
    }

    // Listen for clients
    if (listen(serverSocket, 5) < 0)
    {
        perror("Listen failed");
        close(serverSocket);
        exit(1);
    }

    printf("TCP Subnetting Server waiting on port %d...\n", PORT);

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

        memset(request, 0, sizeof(request));

        // Receive request until client closes its sending side
        size_t received = 0;
        int n;

        while ((n = recv(clientSocket,
                         request + received,
                         sizeof(request) - received - 1, 0)) > 0)
        {
            received += n;

            if (received >= sizeof(request) - 1)
                break;
        }

        request[received] = '\0';

        // Extract IP and required subnet count
        char extra;

        if (sscanf(request, "%15s %d %c",
                   ip, &required, &extra) != 2)
        {
            strcpy(result, "Invalid request format.\n");
        }
        else
        {
            printf("\nReceived IP: %s\n", ip);
            printf("Required subnets: %d\n", required);

            calculateSubnet(ip, required,
                            result, sizeof(result));
        }

        // Send result to client
        size_t total = strlen(result);
        size_t sent = 0;

        while (sent < total)
        {
            int s = send(clientSocket, result + sent,
                         total - sent, 0);

            if (s <= 0)
                break;

            sent += s;
        }

        close(clientSocket);
        printf("Result sent to client.\n");
    }

    close(serverSocket);
    return 0;
}
