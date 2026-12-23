# RCOM — Computer Networks

Course project for **Computer Networks** in the 3rd year of **L.EIC** at FEUP.

- **Lab 1** — reliable file transfer over a serial link: a link layer (framing,
  error control, retransmissions) and an application protocol on top of it.
- **Lab 2** — an FTP download client (Part 1) and the network configuration and
  analysis experiments done on the laboratory bench (Part 2).

Both labs use POSIX APIs (Lab 1 also uses `termios`, `alarm(2)` and `socat`), so
they run on Linux, macOS or WSL, not on native Windows.

## Repository structure

```
.
├── README.md
├── AGENTS.md
├── lab1/
│   ├── src/
│   │   ├── main.c                  # argument parsing (course file)
│   │   ├── link_layer.c/.h         # link protocol: SET/UA, I, RR/REJ, DISC
│   │   ├── frame.c/.h              # framing, BCC and byte-stuffing helpers
│   │   ├── application_layer.c/.h  # START/DATA/END packets and TLVs
│   │   ├── serial_port.c/.h        # serial-port API (course files)
│   │   └── alarm_sigaction.c/.h    # timeouts via alarm(2)
│   ├── cable/cable.c               # virtual cable (course file)
│   ├── tests/selftest.c            # tests for the framing helpers
│   ├── relatorio/                  # Lab 1 report
│   ├── Makefile
│   ├── penguin.gif                 # sample file
│   └── README.txt                  # original assignment notes
└── lab2/
    ├── download.c                  # FTP session: login, CWD, PASV, RETR, save
    ├── ftp.c/.h                    # sockets and control-connection helpers
    ├── url.c/.h                    # ftp:// URL parsing
    ├── Makefile
    ├── exp1/ … exp4/               # experiment reports and captures
    └── exp5/                       # DNS capture
```

## Lab 1 — serial link file transfer

### Link layer

HDLC-style framing with stop-and-wait and alternating sequence numbers (0/1):

```
supervisory: F | A | C | BCC1 | F
information: F | A | C | BCC1 | data | BCC2 | F
```

- `F = 0x7E`; `A` is `0x03` for commands and `0x01` for replies;
  `BCC1 = A ^ C`; `BCC2` is the XOR of all data bytes.
- Byte stuffing applies to everything after `BCC1`: `0x7E → 0x7D 0x5E` and
  `0x7D → 0x7D 0x5D`.
- Setup uses SET/UA and teardown uses DISC/UA, with retransmissions on timeout.
- Data is acknowledged with RR; REJ asks for retransmission; duplicates are
  detected by their sequence number and discarded.
- Errors, timeouts and retransmissions are counted and printed at the end.

### Application layer

Packets are `C | L2 | L1 | payload`, with a payload of `256 * L2 + L1` bytes:

| Type | `C` | Contents |
| ---- | --- | -------- |
| START | `1` | metadata TLVs |
| DATA | `2` | file bytes (997 per packet by default) |
| END | `3` | same TLVs as START |

TLV type `0` is the file size (4 bytes, big endian) and type `1` is the file
name (up to 255 bytes). The data chunk size can be changed at compile time with
`-DAPP_DATA_CHUNK=...`.

### Build and run

```bash
cd lab1
make                # builds bin/main and bin/cable
```

`socat` is required for the virtual cable. Use one terminal per command:

```bash
make run_cable      # virtual cable (asks for sudo)
make run_rx         # receiver
make run_tx         # transmitter
make check_files    # compare the sent and received files
```

Or run the program directly:

```
./bin/main <port> <baudrate> <tx|rx> <file>
```

The cable terminal accepts `off`, `on`, `ber <rate>`, `prop <µs>`,
`log <file>` and `quit`, to test the protocol with errors and disconnections.

### Tests

```bash
cd lab1
gcc -Wall -Wextra -I src src/frame.c tests/selftest.c -o tests/selftest
./tests/selftest
```

The files marked as course files, and the `Makefile`, must not be changed.

## Lab 2 — Part 1: FTP download client

Downloads one file, using the URL syntax of RFC 1738 and the protocol of
RFC 959.

```bash
cd lab2
make
./download ftp://[<user>:<password>@]<host>[:<port>]/<path>
```

Without user information the client logs in as `anonymous` / `anonymous@`. The
file is saved in the current directory.

```bash
./download ftp://demo:password@test.rebex.net/readme.txt
./download ftp://ftp.netlab.fe.up.pt/pipe.txt    # lab network only
```

The session is:

1. connect to port 21 (or the port in the URL);
2. `USER`, `PASS`, `TYPE I`;
3. `CWD` into the directory of the file (if it fails, the full path is used);
4. `PASV`, then open the data connection;
5. `RETR`, save until end of file and check the `226` reply;
6. `QUIT`.

A partial file is removed if the transfer fails, and every socket has a 30 s
timeout.

Limitations: IPv4 and passive mode only; `%XX` escapes in the URL are not
decoded; the password is printed in the session log.

## Lab 2 — Part 2: network experiments

| Experiment | Topic | In the repository |
| ---------- | ----- | ----------------- |
| 1 | IP network: addressing, routing table, ARP and ICMP | report and capture |
| 2 | Two bridges on the MikroTik switch: broadcast domains | report, captures and screenshots |
| 3 | Linux router between two subnets: static routes and forwarding | report and captures |
| 4 | Commercial router, NAT and ICMP redirects | report and captures |
| 5 | DNS | capture only |
| 6 | TCP connections, ARQ and congestion control | captures not included (too large) |

The reports are written in Portuguese.
