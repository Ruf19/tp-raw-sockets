# TP Raw Sockets & IP Spoofing (C / Linux)

Lab project demonstrating raw sockets, manual IPv4 header crafting, IP spoofing (`9.9.9.9`), and packet capture/detection in C on an **isolated local Linux network**.

## Files

- `sender.c` — Builds an IPv4 packet (protocol `253`, RFC 3692 experimental) with a forged source IP (`9.9.9.9` by default) and sends it using a raw socket (`SOCK_RAW`, `IPPROTO_RAW`, `IP_HDRINCL`).
- `receiver.c` — Captures IPv4 packets on a network interface (`AF_PACKET`, `SOCK_RAW`), displays **Source IP**, **Destination IP**, **Protocol**, **Packet Size**, **TTL**, and **Source MAC**, and flags spoofed source IPs compared to the real sender IP.
- `Makefile` — Compiles both programs.

## Requirements

- Two **Linux** machines (or two Linux VMs) on the **same isolated local network** (e.g., Internal Network, Host-Only, or local switch/router).
  - **Note:** Do **not** run this over the public internet — ISPs drop spoofed packets and the lab requires an isolated network.
- `gcc` and `make` (`sudo apt install -y build-essential` on Ubuntu/Debian).
- `sudo` privileges (raw sockets require `CAP_NET_RAW`).

## No Code Changes Needed!

You do **not** need to edit `sender.c` or `receiver.c` on another computer. Just replace the IP addresses and network interface name in the commands below.

## Setup (on both machines)

1. Clone the repository and compile:
   ```bash
   git clone https://github.com/Ruf19/tp-raw-sockets.git
   cd tp-raw-sockets
   make
   ```
   *(Or compile manually: `gcc -Wall sender.c -o sender` and `gcc -Wall receiver.c -o receiver`)*

2. Find each machine's **interface name** and **IPv4 address** on the shared local network:
   ```bash
   ip a
   ```
   Write down:
   - `<SENDER_IP>` — real IP of Machine A (e.g. `192.168.56.10`)
   - `<RECEIVER_IP>` — real IP of Machine B (e.g. `192.168.56.20`)
   - `<RECEIVER_IFACE>` — network interface on Machine B connected to the same local network (e.g. `enp0s8`, `eth0`, `wlan0`)

3. Verify connectivity from Machine A to Machine B:
   ```bash
   ping -c 3 <RECEIVER_IP>
   ```

## How to Run

### 1. On Machine B (Receiver)
```bash
sudo ./receiver <RECEIVER_IFACE> <SENDER_IP>
```
Example:
```bash
sudo ./receiver enp0s8 192.168.56.10
```

### 2. On Machine A (Sender)
First send a **normal** packet (using Machine A's real IP) to confirm detection works:
```bash
sudo ./sender <RECEIVER_IP> <SENDER_IP>
```
Then send the **spoofed** packet (source IP defaults to `9.9.9.9`):
```bash
sudo ./sender <RECEIVER_IP>
```

## Example Output

**Sender (Machine A):**
```text
Sent 38 bytes: 192.168.56.10 -> 192.168.56.20 (proto=253, TTL=64)
Sent 38 bytes: 9.9.9.9 -> 192.168.56.20 (proto=253, TTL=64)
```

**Receiver (Machine B):**
```text
Listening on enp0s8 (expected sender IP: 192.168.56.10, proto=253)...

--- Packet Captured ---
Source IP      : 192.168.56.10
Destination IP : 192.168.56.20
Protocol       : 253
Packet Size    : 38 bytes
TTL            : 64
Source MAC     : 08:00:27:96:13:29
[OK] Source IP matches real sender (192.168.56.10)

--- Packet Captured ---
Source IP      : 9.9.9.9
Destination IP : 192.168.56.20
Protocol       : 253
Packet Size    : 38 bytes
TTL            : 64
Source MAC     : 08:00:27:96:13:29
[ALERT] SPOOFED IP! Packet claims 9.9.9.9, real sender is 192.168.56.10
```

## Quick Notes & Troubleshooting

- **Nothing captured on Machine B?**
  - Make sure you used the right `<RECEIVER_IFACE>` (not `lo` or the NAT interface).
  - Verify `ping -c 2 <RECEIVER_IP>` works from Machine A.
  - On VMs, confirm both adapters are attached to the same *Internal Network* or *Host-Only* network.
- **Want to capture all IPv4 packets instead of only protocol `253`?**
  - Remove the line `if (ip->protocol != TEST_PROTO) continue;` in `receiver.c` and recompile with `make`.
- **Want to use a different protocol (e.g. UDP `17` or ICMP `1`)?**
  - Change `#define TEST_PROTO 253` in both `sender.c` and `receiver.c` and recompile.
- **Optional verification with `tcpdump`:**
  ```bash
  sudo tcpdump -i <RECEIVER_IFACE> -nn -v "src host 9.9.9.9"
  ```
