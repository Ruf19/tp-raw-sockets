#include <arpa/inet.h>
#include <linux/if_packet.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <netinet/ip.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define TEST_PROTO 253           /* Must match sender.c */

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: sudo %s <interface> <real_sender_ip>\n", argv[0]);
        return 1;
    }

    const char *iface = argv[1];
    const char *real_sender_ip = argv[2];

    /* Open raw socket at Ethernet layer to capture IPv4 packets */
    int sock = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_IP));
    if (sock < 0) { perror("socket"); return 1; }

    /* Bind to the lab interface (e.g., enp0s8) */
    unsigned int ifindex = if_nametoindex(iface);
    if (ifindex == 0) { perror("if_nametoindex"); close(sock); return 1; }

    struct sockaddr_ll sll = {0};
    sll.sll_family   = AF_PACKET;
    sll.sll_protocol = htons(ETH_P_IP);
    sll.sll_ifindex  = (int)ifindex;
    if (bind(sock, (struct sockaddr *)&sll, sizeof(sll)) < 0) {
        perror("bind"); close(sock); return 1;
    }

    printf("Listening on %s (expected sender IP: %s, proto=%d)...\n",
           iface, real_sender_ip, TEST_PROTO);

    unsigned char buf[2048];
    while (1) {
        ssize_t n = recv(sock, buf, sizeof(buf), 0);
        if (n < (ssize_t)(sizeof(struct ethhdr) + sizeof(struct iphdr)))
            continue;

        struct ethhdr *eth = (struct ethhdr *)buf;
        struct iphdr  *ip  = (struct iphdr *)(buf + sizeof(struct ethhdr));

        if (ip->version != 4 || ip->ihl < 5) continue;
        if (ip->protocol != TEST_PROTO) continue;   /* Remove this line to see all IP packets */

        char src_ip[INET_ADDRSTRLEN], dst_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &ip->saddr, src_ip, sizeof(src_ip));
        inet_ntop(AF_INET, &ip->daddr, dst_ip, sizeof(dst_ip));

        printf("\n--- Packet Captured ---\n");
        printf("Source IP      : %s\n", src_ip);
        printf("Destination IP : %s\n", dst_ip);
        printf("Protocol       : %u\n", ip->protocol);
        printf("Packet Size    : %u bytes\n", ntohs(ip->tot_len));
        printf("TTL            : %u\n", ip->ttl);
        printf("Source MAC     : %02x:%02x:%02x:%02x:%02x:%02x\n",
               eth->h_source[0], eth->h_source[1], eth->h_source[2],
               eth->h_source[3], eth->h_source[4], eth->h_source[5]);

        if (strcmp(src_ip, real_sender_ip) != 0) {
            printf("[ALERT] SPOOFED IP! Packet claims %s, real sender is %s\n",
                   src_ip, real_sender_ip);
        } else {
            printf("[OK] Source IP matches real sender (%s)\n", real_sender_ip);
        }
    }

    close(sock);
    return 0;
}
