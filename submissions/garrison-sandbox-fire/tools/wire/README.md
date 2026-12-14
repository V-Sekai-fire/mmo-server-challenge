# The wire: bots over a cable (tick level 1)

On loopback the bots' receive runs inside the server's `sendmmsg`, so a profile charges it to the server. Here the
server and the bots run in two rootful podman quadlets, each owning an address on a physical NIC through a macvlan:
the server at 10.77.0.1 on `enp6s0` (igc, 2.5 Gbit/s), the bots at 10.77.0.2 on a USB NIC (`enp2s0f0u2u1`, RTL8156,
2.5 Gbit/s); a direct cable joins the two NICs (a home router blocked a device past about 2,000 concurrent
flows), and the desk keeps its uplink on its other NIC. Each container has its own network namespace, so the
desk's firewall is not in the path (the box has none). Both run the flake's devshell from the host's `/nix`
(`/opt/garrison/devshell.sh` for `run.sh`, `target/harness-devshell.sh` for `ip` and the bots) and `tide-bot` built
in the harness devshell (`target/release`).

Install (root), once; the first start pulls `ubuntu:24.04`:

    sudo install -m644 tools/wire/*.network tools/wire/*.container /etc/containers/systemd/
    sudo install -m644 tools/wire/garrison-wire-irqs.service tools/wire/garrison-wire-setup.service /etc/systemd/system/
    sudo systemctl daemon-reload

Run:

    sudo systemctl start garrison-wire-setup        # setup.sh's sysctls; the desk on the cable as wire0, 10.77.0.3
    sudo systemctl start garrison-wire-irqs         # bots' NIC interrupts on 4-7,12-15, the server's on 0-3,8-11
    sudo systemctl start garrison-wire-server       # run.sh at 10.77.0.1:7400 on CPUs 0-3,8-11
    sudo systemctl start garrison-wire-bots@5048    # 5,048 bots on CPUs 4-7,12-15 for 900 s

Logs: `journalctl -u garrison-wire-server` (the tick lines), `journalctl -u garrison-wire-bots@5048`. Stop them
in reverse; stopping `garrison-wire-irqs` starts irqbalance again.

Watching in a browser: a macvlan's parent cannot reach its child, so the web bridge runs on the host and reaches
the server through its own macvlan on enp6s0 (wire0, 10.77.0.3, set by `garrison-wire-setup`):
`tide-bridge --listen 127.0.0.1:8097 --web web --data data` with `TIDE_SERVER=10.77.0.1:7400`, and
`tailscale funnel --bg 8097` publishes it over HTTPS.

Checks that it is the wire: `ip -s link show enp6s0` and the USB NIC's counters both count the traffic; BPF finds
no bot receive inside the server's `sendmmsg`. The files name this desk's NICs and CPUs; edit them for another desk.
