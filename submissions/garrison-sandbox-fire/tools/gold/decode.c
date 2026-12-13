// Decode a pcap of a Tidepool UDP run into the gold check's facts.
// Usage: decode <trace.pcap> <first server port>  > facts.txt
// Lines: "own T ID X Y"      a player's own position at tick T (TICK_END)
//        "seen T OBS ID X Y" OBS was sent ID's position at tick T (STATE of T)
// Datagram and frame layouts: harness docs/PROTOCOL.md (UDP transport) and
// docs/CORE.md (Messages). Server datagrams batched with UDP GSO arrive here
// unsplit; every segment starts with the same DATA header, which gives the cut.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXC 65536
static uint32_t client_id[MAXC]; // client UDP port -> player id (from WELCOME)
static unsigned char *rel_bits[MAXC];
static uint32_t port0;
static long n_dgrams, n_gso, n_dup, n_bad, n_own, n_seen;

static uint32_t u32(const unsigned char *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16(const unsigned char *p) { uint16_t v; memcpy(&v, p, 2); return v; }
static float f32(const unsigned char *p) { float v; memcpy(&v, p, 4); return v; }

static int rel_new(uint16_t c, uint32_t seq) { // first time this reliable seq is handled for c
	if (seq >= (1u << 24)) return 1;
	if (!rel_bits[c]) rel_bits[c] = calloc(1u << 21, 1);
	unsigned char *b = rel_bits[c];
	if (b[seq >> 3] & (1 << (seq & 7))) return 0;
	b[seq >> 3] |= (unsigned char)(1 << (seq & 7));
	return 1;
}

static void frames(uint16_t c, uint32_t dtick, const unsigned char *p, size_t n) {
	size_t o = 0;
	while (o + 3 <= n) {
		uint16_t len = u16(p + o);
		if (len == 0) break; // zero padding ends the unreliable tail
		if (o + 2 + len > n) { n_bad++; return; }
		const unsigned char *f = p + o + 2;
		uint8_t op = f[0];
		if (op == 0x81 && len >= 1 + 4) client_id[c] = u32(f + 1); // WELCOME
		else if (op == 0x82 && len >= 1 + 6) { // STATE
			uint32_t t = u32(f + 1);
			uint16_t k = u16(f + 5);
			if ((size_t)len < 7 + (size_t)k * 13) { n_bad++; return; }
			for (uint16_t i = 0; i < k; i++) {
				const unsigned char *r = f + 7 + i * 13;
				if (client_id[c]) printf("seen %u %u %u %.9g %.9g\n", t, client_id[c], u32(r), f32(r + 4), f32(r + 8)), n_seen++;
			}
		} else if (op == 0x87 && len >= 1 + 16) { // TICK_END
			if (client_id[c]) printf("own %u %u %.9g %.9g\n", u32(f + 1), client_id[c], f32(f + 9), f32(f + 13)), n_own++;
		}
		(void)dtick;
		o += 2 + len;
	}
}

static long n_hs;
static void data(uint16_t c, const unsigned char *p, size_t n) {
	if (n >= 1 && (p[0] == 2 || p[0] == 4 || p[0] == 6)) { n_hs++; return; } // CHALLENGE, ACCEPT, BYE
	if (n < 21 || p[0] != 5) { n_bad++; return; }
	uint32_t tick = u32(p + 9);
	uint16_t nrel = u16(p + 19);
	size_t o = 21;
	for (uint16_t i = 0; i < nrel; i++) {
		if (o + 6 > n) { n_bad++; return; }
		uint32_t seq = u32(p + o);
		uint16_t len = u16(p + o + 4);
		if (o + 6 + len > n) { n_bad++; return; }
		if (rel_new(c, seq)) frames(c, tick, p + o + 6, len);
		else n_dup++;
		o += 6 + len;
	}
	frames(c, tick, p + o, n - o);
}

static void server_payload(uint16_t c, const unsigned char *p, size_t n) {
	if (n <= 1400) { n_dgrams++; data(c, p, n); return; }
	// GSO: the smallest segment size k at which every k-th byte opens a DATA
	// header with this datagram's session.
	uint32_t sess = u32(p + 1);
	for (size_t k = 21; k <= 1400; k++) {
		int ok = 1;
		for (size_t o = k; o < n && ok; o += k) ok = o + 21 <= n && p[o] == 5 && u32(p + o + 1) == sess;
		if (!ok) continue;
		n_gso++;
		for (size_t o = 0; o < n; o += k) { n_dgrams++; data(c, p + o, o + k <= n ? k : n - o); }
		return;
	}
	n_bad++;
}

int main(int argc, char **argv) {
	if (argc != 3) { fprintf(stderr, "usage: decode <trace.pcap> <first server port>\n"); return 2; }
	port0 = (uint32_t)atoi(argv[2]);
	FILE *fp = fopen(argv[1], "rb");
	if (!fp) { perror(argv[1]); return 1; }
	unsigned char gh[24];
	if (fread(gh, 1, 24, fp) != 24 || u32(gh) != 0xa1b2c3d4) { fprintf(stderr, "decode: not a little-endian pcap\n"); return 1; }
	uint32_t link = u32(gh + 20);
	size_t l2 = link == 1 ? 14 : link == 113 ? 16 : link == 0 ? 4 : (size_t)-1;
	if (l2 == (size_t)-1) { fprintf(stderr, "decode: link type %u\n", link); return 1; }
	static unsigned char buf[1 << 18];
	unsigned char rh[16];
	long pkts = 0;
	while (fread(rh, 1, 16, fp) == 16) {
		uint32_t cap = u32(rh + 8);
		if (cap > sizeof buf || fread(buf, 1, cap, fp) != cap) { n_bad++; break; }
		pkts++;
		if (cap < l2 + 20 + 8) continue;
		const unsigned char *ip = buf + l2;
		if ((ip[0] >> 4) != 4 || ip[9] != 17) continue;
		size_t ihl = (size_t)(ip[0] & 15) * 4;
		const unsigned char *udp = ip + ihl;
		uint16_t sp = (uint16_t)(udp[0] << 8 | udp[1]), dp = (uint16_t)(udp[2] << 8 | udp[3]);
		size_t ulen = (size_t)(udp[4] << 8 | udp[5]);
		const unsigned char *pl = udp + 8;
		size_t n = (size_t)(buf + cap - pl);
		if (ulen >= 8 && ulen - 8 < n) n = ulen - 8;
		if (sp >= port0 && sp < port0 + 16 && !(dp >= port0 && dp < port0 + 16)) server_payload(dp, pl, n);
	}
	fprintf(stderr, "decode: %ld packets, %ld server datagrams (%ld GSO batches), %ld reliable duplicates, %ld handshake, %ld malformed; %ld own, %ld seen\n",
	        pkts, n_dgrams, n_gso, n_dup, n_hs, n_bad, n_own, n_seen);
	return n_bad ? 1 : 0;
}
