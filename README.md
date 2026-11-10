*This project has been created as part of the 42 curriculum by miguel-f, leiamart, jose-daf.*

# ft_irc

## Description

`ft_irc` is an IRC server written in **C++98**, following the core of
[RFC 2812](https://datatracker.ietf.org/doc/html/rfc2812). It lets several
real IRC clients (tested with **irssi** and **nc**) connect over TCP/IP,
authenticate with a password, and chat in private or in channels.

Key design points:

- A **single `poll()` loop** handles all sockets; every `accept()`, `recv()` and `send()` happens only after `poll()` reports the event.
- All sockets are **non-blocking** (`fcntl(fd, F_SETFL, O_NONBLOCK)`).
- Each client has an **output buffer** flushed on `POLLOUT`, so a paused client (`Ctrl+Z`) never blocks the server.
- Partial commands are buffered per client until `\r\n` is received.
- `SIGPIPE` is ignored; `SIGINT`/`SIGQUIT` trigger a clean shutdown (no leaks, no open fds).

### Supported commands

| Command | Description |
| :--- | :--- |
| `PASS`, `NICK`, `USER` | Registration and authentication |
| `CAP`, `PING`, `PONG`, `QUIT` | Client negotiation and connection handling |
| `JOIN`, `PART` | Enter / leave channels |
| `PRIVMSG`, `NOTICE` | Messages to users and channels |
| `KICK` | Eject a user from a channel (operators) |
| `INVITE` | Invite a user to a channel (operators) |
| `TOPIC` | View or change the channel topic |
| `MODE` | `i` (invite-only), `t` (topic restricted), `k` (key), `o` (operator), `l` (user limit) |

## Instructions

### Requirements

A C++ compiler with C++98 support (`c++`) and `make`.

### Build

```bash
make        # builds ./ircserv
make clean  # removes object files
make fclean # removes objects and binary
make re     # full rebuild
```

Compiled with `-Wall -Wextra -Werror -std=c++98`.

### Run

```bash
./ircserv <port> <password>
# example
./ircserv 6667 password
```

### Connect

With **nc**:

```bash
nc 127.0.0.1 6667
PASS password
NICK alice
USER alice 0 * :Alice
JOIN #42
PRIVMSG #42 :Hello everyone!
```

With **irssi**:

```
/connect localhost 6667 password alice
/join #42
```

### Tests

```bash
python3 tests/eval_checks.py ./ircserv       # 62 checks simulating the 42 evaluation sheet
python3 tests/fuzz_test.py ./ircserv 1        # fuzzing / stress (use an ASan build to detect memory errors)
python3 tests/stress_test.py 6667 password   # Ctrl+Z-like flood and kill -9 tests
valgrind --leak-check=full --show-leak-kinds=all --track-fds=yes ./ircserv 6667 password
```

## Resources

- [RFC 1459 – Internet Relay Chat Protocol](https://datatracker.ietf.org/doc/html/rfc1459)
- [RFC 2812 – IRC: Client Protocol](https://datatracker.ietf.org/doc/html/rfc2812)
- [Modern IRC Client Protocol](https://modern.ircdocs.horse/)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- `man poll`, `man socket`, `man fcntl`, `man recv`, `man send`

### Use of AI

AI tools were used as a support for debugging build errors, writing the stress-test script
(`tests/stress_test.py`), running the Valgrind audit, and drafting this README.
All generated content was reviewed, tested and understood by the team.