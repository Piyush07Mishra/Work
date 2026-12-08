
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <pcap.h>
#include <net/ethernet.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>

void print_mac(const unsigned char *mac)
{
    printf("%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2],
           mac[3], mac[4], mac[5]);
}

void packet_analyzer(unsigned char *args,
                     const struct pcap_pkthdr *header,
                     const unsigned char *packet)
{
    (void)args;

    printf("\n====================================\n");
    printf("        PACKET ANALYSIS\n");
    printf("====================================\n");

    printf("Packet Length: %u bytes\n", header->len);
    printf("Captured Length: %u bytes\n", header->caplen);

    // Check Ethernet header
    if (header->caplen < sizeof(struct ether_header))
        return;

    struct ether_header *eth =
        (struct ether_header *)packet;

    printf("\n--- ETHERNET HEADER ---\n");

    printf("Source MAC Address      : ");
    print_mac(eth->ether_shost);

    printf("\nDestination MAC Address : ");
    print_mac(eth->ether_dhost);

    printf("\nEtherType               : 0x%04X\n",
           ntohs(eth->ether_type));

    // Check IPv4 packet
    if (ntohs(eth->ether_type) != ETHERTYPE_IP)
    {
        printf("\nNot an IPv4 packet.\n");
        return;
    }

    // IP header starts after Ethernet header
    const unsigned char *ip_start =
        packet + sizeof(struct ether_header);

    unsigned int remaining =
        header->caplen - sizeof(struct ether_header);

    if (remaining < sizeof(struct ip))
        return;

    struct ip *ip = (struct ip *)ip_start;

    unsigned int ip_header_len = ip->ip_hl * 4;

    if (ip->ip_v != 4 ||
        ip_header_len < sizeof(struct ip) ||
        remaining < ip_header_len)
        return;

    unsigned int ip_total_len = ntohs(ip->ip_len);

    if (ip_total_len < ip_header_len)
        return;

    printf("\n--- IP HEADER ---\n");

    printf("IP Version              : %d\n", ip->ip_v);
    printf("IP Header Length        : %u bytes\n",
           ip_header_len);

    printf("Total Length            : %u bytes\n",
           ip_total_len);

    printf("TTL                     : %d\n", ip->ip_ttl);

    printf("Protocol                : %d\n", ip->ip_p);

    printf("Source IP Address       : %s\n",
           inet_ntoa(ip->ip_src));

    printf("Destination IP Address  : %s\n",
           inet_ntoa(ip->ip_dst));

    unsigned int available =
        remaining < ip_total_len ? remaining : ip_total_len;

    // Check for fragmented IP packets
    unsigned int fragment_offset =
        ntohs(ip->ip_off) & IP_OFFMASK;

    if (fragment_offset != 0)
    {
        printf("\nFragmented IP packet: transport header unavailable.\n");
        return;
    }

    // Transport header starts after IP header
    const unsigned char *transport =
        ip_start + ip_header_len;

    unsigned int transport_len =
        available - ip_header_len;

    // TCP ANALYSIS
    if (ip->ip_p == IPPROTO_TCP)
    {
        printf("\n--- TCP HEADER ---\n");

        if (transport_len < sizeof(struct tcphdr))
            return;

        struct tcphdr *tcp =
            (struct tcphdr *)transport;

        unsigned int tcp_header_len =
            tcp->doff * 4;

        if (tcp_header_len < sizeof(struct tcphdr) ||
            transport_len < tcp_header_len)
            return;

        printf("Source Port             : %u\n",
               ntohs(tcp->source));

        printf("Destination Port        : %u\n",
               ntohs(tcp->dest));

        printf("Sequence Number         : %u\n",
               ntohl(tcp->seq));

        printf("Acknowledgment Number   : %u\n",
               ntohl(tcp->ack_seq));

        printf("TCP Header Length       : %u bytes\n",
               tcp_header_len);

        printf("Window Size             : %u\n",
               ntohs(tcp->window));

        printf("Checksum                : %u\n",
               ntohs(tcp->check));

        printf("TCP Flags:\n");
        printf("SYN: %d  ACK: %d  FIN: %d\n",
               tcp->syn, tcp->ack, tcp->fin);

        printf("RST: %d  PSH: %d  URG: %d\n",
               tcp->rst, tcp->psh, tcp->urg);
    }

    // UDP ANALYSIS
    else if (ip->ip_p == IPPROTO_UDP)
    {
        printf("\n--- UDP HEADER ---\n");

        if (transport_len < sizeof(struct udphdr))
            return;

        struct udphdr *udp =
            (struct udphdr *)transport;

        printf("Source Port             : %u\n",
               ntohs(udp->source));

        printf("Destination Port        : %u\n",
               ntohs(udp->dest));

        printf("UDP Length              : %u bytes\n",
               ntohs(udp->len));

        printf("Checksum                : %u\n",
               ntohs(udp->check));
    }

    else
    {
        printf("\nOther Transport Protocol: %d\n",
               ip->ip_p);
    }

    printf("\n====================================\n");
}

int main(int argc, char *argv[])
{
    pcap_t *handle;
    char error_buffer[PCAP_ERRBUF_SIZE];

    if (argc != 2)
    {
        printf("Usage: %s <capture.pcap>\n", argv[0]);
        return 1;
    }

    // Open the saved Wireshark capture file
    handle = pcap_open_offline(argv[1], error_buffer);

    if (handle == NULL)
    {
        printf("Error opening file: %s\n", error_buffer);
        return 1;
    }

    printf("\nReading packets from: %s\n", argv[1]);

    // Read and analyse each packet
    if (pcap_loop(handle, 0, packet_analyzer, NULL) < 0)
    {
        printf("Error reading packets: %s\n",
               pcap_geterr(handle));
        pcap_close(handle);
        return 1;
    }

    printf("\nPacket analysis completed successfully!\n");

    pcap_close(handle);

    return 0;
}
