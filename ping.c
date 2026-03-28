// ping_macos.c — minimal ICMP Echo (IPv4) for macOS/Darwin
#define _DARWIN_C_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>        // struct ip, ip_hl, ip_ttl
#include <netinet/ip_icmp.h>   // struct icmp, icmp_* fields
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <pthread.h>
#include <unistd.h>

int argc;
char **argv;

static uint16_t csum(const void *data, size_t len) {
    const uint16_t *p = data;
    uint32_t sum = 0;
    for (; len > 1; len -= 2) sum += *p++;
    if (len) sum += *(const uint8_t *)p;
    while (sum >> 16) sum = (sum & 0xFFFF) + (sum >> 16);
    return (uint16_t)(~sum);
}

void foo(int id) {
    while(1) {
        if (argc != 2) { fprintf(stderr, "usage: %s <host-or-ip>\n", argv[0]); return; }

        // Resolve destination (IPv4)
        struct addrinfo hints = {0}, *res = NULL;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_RAW;
        hints.ai_protocol = IPPROTO_ICMP;
        int rc = getaddrinfo(argv[1], NULL, &hints, &res);
        if (rc) { fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rc)); return; }
        struct sockaddr_in dst = *(struct sockaddr_in *)res->ai_addr;

        // Raw ICMP socket (needs sudo on macOS)
        int s = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
        if (s < 0) { perror("socket"); return; }

        // TTL + recv timeout
        int ttl = 64;
        setsockopt(s, IPPROTO_IP, IP_TTL, &ttl, sizeof(ttl));
        struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

        // Build ICMP Echo Request (BSD struct icmp)
        uint8_t packet[64] = {0};
        struct icmp *icmp = (struct icmp *)packet;
        icmp->icmp_type = ICMP_ECHO;       // 8
        icmp->icmp_code = 0;
        icmp->icmp_id   = htons(getpid() & 0xFFFF);
        icmp->icmp_seq  = htons(1);

        // Put a timestamp in payload (right after icmp header)
        struct timeval *t0 = (struct timeval *)(packet + sizeof(struct icmp));
        gettimeofday(t0, NULL);

        size_t pktlen = sizeof(struct icmp) + sizeof(*t0);
        icmp->icmp_cksum = 0;
        icmp->icmp_cksum = csum(packet, pktlen);

        // Send
        if (sendto(s, packet, pktlen, 0, (struct sockaddr *)&dst, sizeof(dst)) < 0) {
            perror("sendto");
            return;
        }

        // Receive (macOS delivers incoming packets WITH the IPv4 header)
        uint8_t buf[1500];
        struct sockaddr_in src;
        socklen_t slen = sizeof(src);
        ssize_t n = recvfrom(s, buf, sizeof(buf), 0, (struct sockaddr *)&src, &slen);
        if (n < 0) { perror("recvfrom"); return; }

        struct ip *ip = (struct ip *)buf;
        size_t iphdr_len = (size_t)(ip->ip_hl << 2);
        if ((size_t)n < iphdr_len + sizeof(struct icmp)) {
            fprintf(stderr, "short packet\n"); return;
        }
        struct icmp *reply = (struct icmp *)(buf + iphdr_len);

        if (reply->icmp_type == ICMP_ECHOREPLY &&
            reply->icmp_id == icmp->icmp_id &&
            reply->icmp_seq == icmp->icmp_seq) {

            struct timeval *t1 = (struct timeval *)((uint8_t *)reply + sizeof(struct icmp));
            struct timeval now; gettimeofday(&now, NULL);
            double rtt_ms = (now.tv_sec - t1->tv_sec) * 1000.0 +
                            (now.tv_usec - t1->tv_usec) / 1000.0;

            char ipstr[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &src.sin_addr, ipstr, sizeof(ipstr));
            printf("Reply from %s: icmp_seq=1 ttl=%u time=%.3f ms\n",
                   ipstr, (unsigned)ip->ip_ttl, rtt_ms);
        } else {
            printf("Got ICMP type=%u code=%u (not echo reply)\n",
                   reply->icmp_type, reply->icmp_code);
        }

        close(s);
        freeaddrinfo(res);
    }
    return;
}

#define NUM_THREADS 5   // how many threads you want
int main(int ac, char **av) {
    argc = ac;
    argv = av;
    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];
    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i;
        if (pthread_create(&threads[i], NULL, (void*)foo, &ids[i]) != 0) {
            perror("pthread_create failed");
            exit(1);
        }
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("All threads finished.\n");
}

