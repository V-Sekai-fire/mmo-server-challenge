# Where GA's tick CPU goes (BPF, 2026-12-13)

The profile behind [the tick inventory](tick-inventory.md)'s shares and fixed
point. Raw windows: `docs/evidence/2026-12-13-tick-profile-5048/`.

`tools/ci/profile_hold.sh`, main b3caa34, seed 42, 5,048 players held. The
server used 1.81 CPUs (5,557 samples at 199 Hz over 15 s). Each sample is put
in one bucket, its innermost owner (exclusive), so the shares add up. 33.3% of
all samples were the bots' loopback receive and the desk's netfilter, not GA's:
left out below.

| Share of all | Share of GA's | Where |
| -------------: | --------------: | ------- |
| 16.4% | 24.6% | kernel send path to the device (`udp_sendmsg`, `ip_make_skb`, route, qdisc) |
| 15.8% | 23.7% | `World::build_view_node`, `was_within` (the AOI walk) |
| 9.0% | 13.4% | `TickPool` spinning and `sched_yield` (threads waiting, burning CPU) |
| 8.2% | 12.2% | `World::emit_view` (frames from the sends) |
| 6.5% | 9.7% | `Udp::send_tick` (reliable queue, packing) |
| 4.4% | 6.6% | receive and poll (`poll_until`, `recvmmsg`, datagram handling) |
| 4.3% | 6.5% | FDB (`commit_start`, `run_block`, network thread) |
| 1.5% | 2.3% | encode, radix sort, grid, tree |
| 0.6% | 0.9% | other |

Caveat: the box was meant to get 4 cores, 8 threads (CPUs 0-3, 8-11), but
`podman exec` did not pass the wrapper's affinity on, so `run.sh` saw all 16
CPUs: 8 tick threads on CPUs 0-7 (one a core) and 8 fdbservers on their
siblings 8-15. The bots (`taskset 4-7,12-15`) shared cores 4-7 with tick
threads. The shares hold; the absolute CPUs are not a c6in's.

Each CPU across the 50 ms tick (`tools/ci/spark.py`, 300 ticks): the tick
threads work from about 3 ms to 30 ms after the tick starts, then idle.

<!-- markdownlint-disable MD013 -->
```text
t01-online5048  (300 ticks; one cell = 1 ms of the 50 ms tick, from tick start)
 cpu core  0         10        20        30        40          busy  idle  peak   (ms since tick start; · idle, ▁ to █ busy; each CPU 0 to 100%)
   0    0  ▂▁·▁▁▁▁▃▄▅▅▆▅▆▆▇▇▇▇▆▆▅▄▃▂▂▁▁▁▁▁···················   27%   73%   86%  server
   1    1  ▂▁·▁▂▁▁▃▄▅▆▆▆▆▇▇▇▇▇▆▅▅▃▃▂▂▁▁▁▁····················   27%   73%   86%  server
   2    2  ▂▁·▁▂▁▂▃▄▅▅▆▆▆▇▇▇▇▇▇▆▅▄▃▂▂▂▁▁▁▁···················   28%   72%   88%  server
   3    3  ▂▁··▂▁▁▃▄▅▅▆▆▆▆▇▆▇▆▆▅▄▃▂▂▁▁▁▁▁····················   26%   74%   83%  server
   4    4  ▂▁·▁▂▁▂▃▄▅▅▅▆▆▅▆▆▆▆▅▅▄▃▃▂▂▁▁▁▁····················   26%   74%   72%  server
   5    5  ▂▁▁▁▂▁▂▄▄▅▅▆▆▆▆▆▆▆▆▆▅▄▃▃▂▂▂▁▁▁▁···················   28%   72%   78%  server
   6    6  ▂▂▁▁▂▁▂▃▄▅▅▆▆▆▆▆▆▆▅▅▅▄▃▃▂▁▁▁▁·▁···················   26%   74%   76%  server
   7    7  ▂▁·▁▂▁▂▃▄▅▅▅▅▅▅▅▅▆▅▅▅▄▃▂▂▁▁▁▁·····················   24%   76%   69%  server
   8    0  ▁▁▁▁▁▁▁▁▁▁·▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁   10%   90%   18%  bots/other
   9    1  ▂▂▂▁▂▂▁▂▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁·▁▁▁▁▁▁▁·▁▁▁·▁··▁··▁   11%   89%   26%  bots/other
  10    2  ▁▂▂▁▂▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁·▁▁▁▁▁▁▁▁▁▁▁   12%   88%   29%  bots/other
  11    3  ▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁·······▁▁▁···    9%   91%   18%  bots/other
  12    4  ▁▂▃▁▁▂▂▂▁▂▂▃▅▅▆▆▇▆▇▇▆▆▅▅▄▃▃▂▂▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁   32%   68%   84%  bots/other
  13    5  ▁▂▄▂▂▃▂▂▂▂▂▃▅▅▆▇▇▇▆▇▇▆▆▅▄▄▃▂▂▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁   34%   66%   85%  bots/other
  14    6  ▁▂▃▁▁▂▁▂▁▂▂▃▄▅▆▆▇▇▇▆▆▆▅▅▄▃▃▂▂▂▁▁▁▁▁▁▁▁·▁····▁▁▁▁·▁   30%   70%   84%  bots/other
  15    7  ▁▂▂▁▁▂▁▂▁▂▂▃▄▅▆▆▇▇▇▇▇▆▆▅▅▄▃▃▂▂▁▁▁▁▁▁▁▁·▁▁▁▁▁▁▁▁▁·▁   32%   68%   87%  bots/other
```
<!-- markdownlint-enable MD013 -->

Not Garrison's: everything after its datagram leaves the device. On the desk and
CI, loopback runs the bots' receive path inside GA's `sendmmsg`; on the official
box the bots are other machines. The gate counts only GA's frames and its kernel
send path, so no gain can come from the harness's side.

Already in place: one GSO buffer a player a tick (`UDP_SEGMENT`), `sendmmsg`
in batches of 32 a socket, 16 sockets, far records every 4th tick, a Morton
tree with whole-node runs, `memcpy` runs of records, a pinned fdbserver and tick
thread a core. At 6,000 players a player-tick is about 860 B: one datagram.

How the leaders do each of these is in [the leaders](tick-leaders.md): Hell
Casino (HC), DOORBUSTER (DB) and Ghost Town (GT); Garrison is GA.
