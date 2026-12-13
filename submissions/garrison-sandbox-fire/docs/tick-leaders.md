# The leaders: how the top entries make the tick cheap

Read 2026-12-13, read-only, for [the tick inventory](tick-inventory.md). Their
entries are cited in `CITATION.cff`.

Hell Casino (HC, 22,000; Nelua + C, with a measured research log), DOORBUSTER
(DB, 20,000; Rust) and Ghost Town (GT, 18,000; Valk). HC measured 6.38 µs a
delivered player-tick at 20,000 players, kernel send included; Garrison (GA)
spends about 11.9 µs of its own CPU a player-tick at 5,048 (where a player sees
fewer others). HC's ceiling is the wire: 16.67 Gbit/s and 1.78 M datagrams a
second at 21,500, with ENA allowance exceedances; its `sendmmsg` costs 93-110
CPU-ms a tick whatever the build. So reaching the leaders is a CPU win of 2x or
more, and past them the wire binds, not CPU.

| Technique | HC | DB | GT | GA |
| --- | --- | --- | --- | --- |
| Records encoded once a tick, in spatial order, spans copied into the packet | yes | yes | yes | yes (Morton `srec_`), but through `view.unrel` then `Packer` (#2) |
| Per-cell occupied bounds: whole cells in or out without per-player tests | yes | yes | interior row spans | Morton node boxes |
| SIMD circle masks at edge cells | SSE/AVX2, 32 wide | AVX-512, 32 wide | no | no (#10) |
| Enter/leave from bit diffs, now against 4 ticks ago | yes | 4-tick bounds | stamps on full ticks | history lookups, `was_within` (#8) |
| Far ring staggered per viewer, near ticks stateless | yes | yes | yes | staggered; near ticks keep state |
| Threads block, no spin | condvar | 200 spins, then park | barrier | spin and `sched_yield` (#12) |
| Separate sender threads, recycled per-port blocks | yes (`DEPTH` 4) | yes (12 blocks) | no | no (#13) |
| Packing straight into the send buffer, no allocation | yes (arena) | yes (`TxBlock`) | yes | no (#2, #3) |
| `sendmmsg` batch | 64 | 128 | 64 | 32 (#5) |
| `UDP_SEGMENT` once on the socket | no | yes | no | cmsg a message |
| Non-final segments padded to one stride | yes | yes | yes | yes (`DGRAM_MAX`) |
| Receive: batched, paced | main thread, 64 | 2 threads, 512, sleep 2 ms | 2 threads, 512, sleep 4 ms | `poll_until` on the tick thread |
| Pinning | no (by choice) | off | no | fdbserver and tick thread a core |
| Connected sockets, io_uring, zerocopy | no | no | no | no |
| Rejected by measurement | tiles 36-38 ms, neighbourhood reuse 34.44 ms, reader thread slower, `-O3 -flto` worse | - | - | - |
