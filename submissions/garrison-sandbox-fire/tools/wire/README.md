# The wire: bots over a cable (tick level 1)

On loopback the bots' receive runs inside the server's `sendmmsg`, so a profile charges it to the server. Here the
bots run in a network namespace that owns a USB NIC (RTL8156, 2.5 Gbit/s, `r8152`): the server's address is remote
from inside it, so packets leave on the USB NIC, cross the router's switch and come back on `enp6s0`.

    sudo install -m644 tools/wire/garrison-wire-*.service /etc/systemd/system/
    sudo systemctl daemon-reload
    sudo systemctl start garrison-wire-setup       # root, once a boot: setup.sh's sysctls and no firewall, as on the box
    sudo systemctl start garrison-wire-netns       # root, once: the NIC into netns gbots
    sudo systemctl start garrison-wire-bots@200    # 200 bots, as setup, inside gbots, for SECS (90) seconds
    sudo systemctl stop garrison-wire-bots@200 garrison-wire-netns   # the NIC returns to the host

Checks that it is the wire: `sudo ip netns exec gbots ip -s link` and `ip -s link show enp6s0` both count the
traffic; the server's profile shows no bot receive inside `sendmmsg`. The units name this desk's NIC, address and
server address (`enp2s0f0u2u1`, 192.168.1.232/24, 192.168.1.230); edit them for another desk.
