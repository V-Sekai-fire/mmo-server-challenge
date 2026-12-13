// Loopback send cost of the server's frame shape (round 4): see the header comment below.
// One tick's sends on loopback, as the server shapes them: V viewers over 16 ports, each a message of S segments
// of 1,400 bytes (the last L bytes), sent by T threads in sendmmsg calls of Q messages. Mode gso: one message a
// viewer with UDP_SEGMENT 1400; mode plain: one message a segment. Sinks never read. Reports CPU (all threads)
// and wall per tick, and CPU per viewer tick. Usage: send_gso <gso|plain> <threads> <viewers> <segs> <last> <batch> <ticks>
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <netinet/udp.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <time.h>
#include <stdlib.h>
#ifndef UDP_SEGMENT
#define UDP_SEGMENT 103
#endif
enum { PORTS = 16, SEG = 1400 };
static int gso, T, V, S, L, Q, R, socks[PORTS];
static struct sockaddr_in sink[PORTS];
static unsigned char payload[64 * SEG];
static pthread_barrier_t go, done;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static double cpu(void) { struct rusage u; getrusage(RUSAGE_SELF, &u); return u.ru_utime.tv_sec + u.ru_utime.tv_usec / 1e6 + u.ru_stime.tv_sec + u.ru_stime.tv_usec / 1e6; }
typedef struct { struct mmsghdr m[256]; struct iovec v[256]; char c[256][CMSG_SPACE(sizeof(uint16_t))]; int n; } Qu;
static void flush(int p, Qu *q) { for (int d = 0; d < q->n;) { int r = sendmmsg(socks[p], q->m + d, (unsigned)(q->n - d), 0); if (r <= 0) break; d += r; } q->n = 0; }
static void add(int p, Qu *q, size_t len, int seg) {
	int i = q->n++; memset(&q->m[i], 0, sizeof q->m[i]);
	q->v[i] = (struct iovec){payload, len};
	struct msghdr *h = &q->m[i].msg_hdr; h->msg_name = &sink[p]; h->msg_namelen = sizeof sink[p]; h->msg_iov = &q->v[i]; h->msg_iovlen = 1;
	if (seg) { h->msg_control = q->c[i]; h->msg_controllen = sizeof q->c[i]; struct cmsghdr *c = CMSG_FIRSTHDR(h);
		c->cmsg_level = SOL_UDP; c->cmsg_type = UDP_SEGMENT; c->cmsg_len = CMSG_LEN(sizeof(uint16_t)); uint16_t s = SEG; memcpy(CMSG_DATA(c), &s, 2); }
	if (q->n >= Q) flush(p, q);
}
static void *worker(void *a) {
	int t = (int)(long)a; Qu *qs = calloc(PORTS, sizeof *qs);
	for (int r = 0; r < R; r++) {
		pthread_barrier_wait(&go);
		for (int v = t; v < V; v += T) {
			int p = v % PORTS; size_t len = (size_t)(S - 1) * SEG + L;
			if (gso && S > 1) add(p, &qs[p], len, 1);
			else for (int s = 0; s < S; s++) add(p, &qs[p], s == S - 1 ? (size_t)L : SEG, 0);
		}
		for (int p = 0; p < PORTS; p++) flush(p, &qs[p]);
		pthread_barrier_wait(&done);
	}
	return 0;
}
int main(int c, char **a) {
	gso = !strcmp(a[1], "gso"); T = atoi(a[2]); V = atoi(a[3]); S = atoi(a[4]); L = atoi(a[5]); Q = atoi(a[6]); R = atoi(a[7]);
	for (int p = 0; p < PORTS; p++) {
		int k = socket(AF_INET, SOCK_DGRAM, 0); struct sockaddr_in s = {.sin_family = AF_INET, .sin_port = htons(17600 + p)};
		inet_pton(AF_INET, "127.0.0.1", &s.sin_addr); if (!getenv("EXTERNAL") && bind(k, (void *)&s, sizeof s)) { perror("bind"); return 1; } sink[p] = s;
		socks[p] = socket(AF_INET, SOCK_DGRAM, 0); int sz = 32 << 20; setsockopt(socks[p], SOL_SOCKET, SO_SNDBUF, &sz, sizeof sz);
	}
	pthread_barrier_init(&go, 0, T + 1); pthread_barrier_init(&done, 0, T + 1); pthread_t th[64];
	for (int t = 0; t < T; t++) pthread_create(&th[t], 0, worker, (void *)(long)t);
	double w = 0, c0 = cpu();
	for (int r = 0; r < R; r++) { double t0 = now(); pthread_barrier_wait(&go); pthread_barrier_wait(&done); w += now() - t0; }
	double cp = cpu() - c0;
	printf("%-5s T %d V %d segs %d last %d batch %d: wall %.2f ms/tick, cpu %.2f ms/tick = %.2f us per viewer tick\n", a[1], T, V, S, L, Q, w / R * 1e3, cp / R * 1e3, cp / R / V * 1e6);
	return 0;
}
