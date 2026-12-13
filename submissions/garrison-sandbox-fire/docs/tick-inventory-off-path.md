# The player tick: off the critical path

What [the tick inventory](tick-inventory.md) moved out: rows no leader has
done, rows out of Garrison's (GA's) control (~~struck out~~: the rules, the
harness's wire format, AWS, or a setting that is not a sysctl), rows measured
or documented to lose, and the web findings behind them. A row comes back to
the critical path only when a leader does it or a profile shows its bucket.

## Not GA's CPU

| Share of all | Share of GA's | Where |
| -------------: | --------------: | ------- |
| ~~33.3%~~ | - | ~~loopback delivery into the bots' sockets and the desk's netfilter, inside GA's `sendmmsg`~~ |

## Rows

| # | Way | Where it cuts | Est. gain | Legal | Cost |
| --: | ----- | --------------- | ----------- | ------- | ------ |
| 6 | `io_uring` sends (`IORING_OP_SENDMSG`, SQPOLL): sends leave the tick threads; no UDP batch like `sendmmsg` (web) | tick wall time; CPU moves to a kernel thread | wall 1.5x, CPU same or worse | yes | large |
| 9 | Emit in walk order (the tree is Morton order): no `sends_k` sort | sort ~1% | small | yes | small |
| 11 | Far ring by temporal coherence: re-test only players near the 150 edge | view walk on due ticks | 2x on far work | yes | medium |
| ~~14~~ | ~~Fewer bytes a record where the format allows (fixed by the harness; far rows already every 4th tick)~~ | ~~copy, NIC~~ | ~~small~~ | ~~yes~~ | ~~small~~ |
| 15 | `setup.sh` sysctls: busy poll, buffer caps (not `*_default`: on CI it reaches the bots) | kernel | small | yes (sysctl only) | small |
| ~~16~~ | ~~qdisc `noqueue`, XPS/RPS by `tc` or sysfs~~ | ~~qdisc lock (`_raw_spin_unlock_irqrestore` 4.6%)~~ | ~~5-10% of send~~ | ~~unclear: not sysctl~~ | ~~small~~ |
| ~~20~~ | ~~Byte queue limits (`enable_bql`) or a shorter Tx queue (`ethtool`, minimum 256): AWS's advice against PPS shaping (web)~~ | ~~Tx queueing~~ | ~~unknown~~ | ~~unclear: not sysctl~~ | ~~small~~ |
| 21 | `MSG_ZEROCOPY` / io_uring zerocopy send | copy | **negative**: costs more than a copy below about 16 KB (kernel docs, netdev) | yes | - |
| ~~22~~ | ~~More ENA queues (c6in.2xlarge has 8, its maximum; changing them needs the instance stopped)~~ | ~~Tx~~ | ~~none available~~ | - | - |
| ~~17~~ | ~~Kernel bypass (AF_XDP, DPDK)~~ | ~~all of send~~ | ~~large~~ | ~~**no** (rule)~~ | - |
| ~~18~~ | ~~Skip or merge ticks to a player~~ | ~~datagrams~~ | ~~large~~ | ~~**no** (20 Hz near records)~~ | - |

## Estimates of the moved rows

| # | Way | Bucket (now) | After | Saves |
| --: | ----- | -------------- | ------: | ------: |
| 6 | io_uring sends | wall time only | - | 0 CPU |
| 15 | sysctls | kernel | - | ~0 CPU |

## From the web (2026-12-13)

- GSO helps most when the socket is connected (no route lookup a packet):
  backs #4. With GSO, `sendmmsg` adds little; GA's one GSO buffer a player is
  already the common advice. No source benchmarks many destinations.
- io_uring has no UDP batch like `sendmmsg`; its zerocopy send loses to a copy
  for small packets (#6, #21).
- AWS enforces a per-instance PPS limit, shaped then dropped, with ENA counters
  to see it (#19, #20); c6in.2xlarge has 8 ENA queues.
- Interest management: two radii (enter at one, leave at the other) is the
  standard hysteresis, which GA has (150/155). Shared per-cell snapshots (#1)
  appear in no source: it was GA's idea, to be proven by the profile.

Sources: `CITATION.cff` (references) at the repository root.
