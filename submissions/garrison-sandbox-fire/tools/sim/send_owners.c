// Send-path micro-benchmark on loopback (round 3, P3): one tick's frames, V viewers of B bytes on 16 ports, sent by
// T threads two ways. shared: as World::send_views does, thread t takes viewers t, t+T, ... (any port) and
// queues per port, flushing a port's queue with sendmmsg at Q messages (server BATCH 32) and at the end.
// owned: as the leader does, thread t claims whole ports from an atomic counter and sends each port's viewers in
// sendmmsg calls of Q. The sinks are 16 bound sockets that never read (the loopback drops past their buffer).
// Reports the median and p99 wall time of a tick over R ticks. Build: cc -O2 -pthread -o send_owners send_owners.c
// Usage: send_owners <shared|owned> <threads> <viewers> <bytes> <batch> <ticks>
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
enum { PORTS = 16 };
static int owned, T, V, B, Q, socks[PORTS];
static struct sockaddr_in sink[PORTS];
static unsigned char *payload;
static atomic_int next_port;
static pthread_barrier_t go, done;
static long long now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000LL + t.tv_nsec; }
typedef struct { struct mmsghdr m[256]; struct iovec v[256]; int n; } Q_t;
static void flush(int p, Q_t *q) {
	for (int d = 0; d < q->n;) { int r = sendmmsg(socks[p], q->m + d, (unsigned)(q->n - d), 0); if (r <= 0) break; d += r; }
	q->n = 0;
}
static void put(int p, Q_t *q) {
	int i = q->n++;
	q->v[i] = (struct iovec){payload, (size_t)B};
	memset(&q->m[i], 0, sizeof q->m[i]);
	q->m[i].msg_hdr.msg_name = &sink[p], q->m[i].msg_hdr.msg_namelen = sizeof sink[p];
	q->m[i].msg_hdr.msg_iov = &q->v[i], q->m[i].msg_hdr.msg_iovlen = 1;
	if (q->n >= Q) flush(p, q);
}
static int R;
static void *worker(void *arg) {
	int t = (int)(long)arg;
	Q_t *qs = calloc(PORTS, sizeof *qs);
	for (int r = 0; r < R; r++) {
		pthread_barrier_wait(&go);
		if (!owned) {
			for (int v = t; v < V; v += T) put(v % PORTS, &qs[v % PORTS]);
			for (int p = 0; p < PORTS; p++) flush(p, &qs[p]);
		} else {
			for (int p; (p = atomic_fetch_add(&next_port, 1)) < PORTS;) {
				for (int v = p; v < V; v += PORTS) put(p, &qs[p]);
				flush(p, &qs[p]);
			}
		}
		pthread_barrier_wait(&done);
	}
	return NULL;
}
static int cmp(const void *a, const void *b) { long long x = *(const long long *)a, y = *(const long long *)b; return (x > y) - (x < y); }
int main(int argc, char **argv) {
	if (argc < 7) { fprintf(stderr, "usage: send_owners <shared|owned> <threads> <viewers> <bytes> <batch> <ticks>\n"); return 2; }
	owned = !strcmp(argv[1], "owned"), T = atoi(argv[2]), V = atoi(argv[3]), B = atoi(argv[4]), Q = atoi(argv[5]), R = atoi(argv[6]);
	if (Q > 256) Q = 256;
	payload = calloc(1, (size_t)B);
	for (int p = 0; p < PORTS; p++) {
		int k = socket(AF_INET, SOCK_DGRAM, 0), sz = 32 << 20;
		struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons((unsigned short)(17400 + p))};
		inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
		if (bind(k, (void *)&a, sizeof a)) { perror("bind sink"); return 1; }
		sink[p] = a;
		socks[p] = socket(AF_INET, SOCK_DGRAM, 0);
		setsockopt(socks[p], SOL_SOCKET, SO_SNDBUF, &sz, sizeof sz);
	}
	pthread_barrier_init(&go, NULL, (unsigned)T + 1), pthread_barrier_init(&done, NULL, (unsigned)T + 1);
	pthread_t th[64];
	for (int t = 0; t < T; t++) pthread_create(&th[t], NULL, worker, (void *)(long)t);
	long long *w = calloc((size_t)R, sizeof *w);
	for (int r = 0; r < R; r++) {
		atomic_store(&next_port, 0);
		long long t0 = now_ns();
		pthread_barrier_wait(&go);
		pthread_barrier_wait(&done);
		w[r] = now_ns() - t0;
	}
	qsort(w, (size_t)R, sizeof *w, cmp);
	printf("%-6s threads %d viewers %d bytes %d batch %d: tick median %.2f ms p99 %.2f ms\n", argv[1], T, V, B, Q, w[R / 2] / 1e6, w[R * 99 / 100] / 1e6);
	return 0;
}
