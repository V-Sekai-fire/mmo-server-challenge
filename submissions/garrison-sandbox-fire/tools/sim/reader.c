// Drain 16 UDP ports (17600..17615) with recvmmsg until killed, as the bots do.
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <poll.h>
#include <stdio.h>
#include <sys/socket.h>
int main(void) {
	int s[16]; struct pollfd pf[16]; static char buf[64][2048]; struct mmsghdr m[64]; struct iovec v[64];
	for (int i = 0; i < 64; i++) { v[i] = (struct iovec){buf[i], 2048}; m[i] = (struct mmsghdr){0}; m[i].msg_hdr.msg_iov = &v[i]; m[i].msg_hdr.msg_iovlen = 1; }
	for (int p = 0; p < 16; p++) { s[p] = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0); int sz = 32 << 20; setsockopt(s[p], SOL_SOCKET, SO_RCVBUF, &sz, sizeof sz);
		struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(17600 + p)}; inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
		if (bind(s[p], (void *)&a, sizeof a)) { perror("bind"); return 1; } pf[p] = (struct pollfd){s[p], POLLIN, 0}; }
	for (;;) { poll(pf, 16, 100); for (int p = 0; p < 16; p++) while (recvmmsg(s[p], m, 64, MSG_DONTWAIT, 0) > 0) {} }
}
