#include <arpa/inet.h>
#include <netinet/ip.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define TEST_PROTO 253           /* RFC 3692 experimental protocol */
#define MSG "TP Raw Socket Test"

/* Compute IPv4 header checksum */
unsigned short checksum(void *data, int len) {
    unsigned short *buf = data;
    unsigned int sum = 0;
    for (; len > 1; len -= 2) sum += *buf++;
    if (len == 1) sum += *(unsigned char *)buf;
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);
    return (unsigned short)(~sum);
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        printf("Usage: sudo %s <dest_ip> [src_ip (default: 9.9.9.9)]\n", argv[0]);
        return 1;
    }

    const char *dst_ip = argv[1];
    const char *src_ip = (argc == 3) ? argv[2] : "9.9.9.9";

    int sock = socket(AF_INET, SOCK_RAW, IPPROTO_RAW);
    if (sock < 0) { perror("socket"); return 1; }

    int one = 1;
    if (setsockopt(sock, IPPROTO_IP, IP_HDRINCL, &one, sizeof(one)) < 0) {
        perror("setsockopt"); close(sock); return 1;
    }

    char packet[512] = {0};
    struct iphdr *ip = (struct iphdr *)packet;
    char *payload = packet + sizeof(struct iphdr);
    int msg_len = strlen(MSG);
    int total_len = sizeof(struct iphdr) + msg_len;

    memcpy(payload, MSG, msg_len);

    /* Fill IP header */
    ip->version  = 4;
    ip->ihl      = 5;
    ip->tot_len  = htons(total_len);
    ip->id       = htons(12345);
    ip->ttl      = 64;
    ip->protocol = TEST_PROTO;
    ip->saddr    = inet_addr(src_ip);
    ip->daddr    = inet_addr(dst_ip);
    ip->check    = checksum(ip, sizeof(struct iphdr));

    struct sockaddr_in dest = {0};
    dest.sin_family = AF_INET;
    dest.sin_addr.s_addr = ip->daddr;

    if (sendto(sock, packet, total_len, 0, (struct sockaddr *)&dest, sizeof(dest)) < 0) {
        perror("sendto"); close(sock); return 1;
    }

    printf("Sent %d bytes: %s -> %s (proto=%d, TTL=%d)\n",
           total_len, src_ip, dst_ip, ip->protocol, ip->ttl);

    close(sock);
    return 0;
}
