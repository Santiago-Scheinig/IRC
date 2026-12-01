*This project has been created as part of the 42 curriculum by eduaserr, sscheini, <login3>.*

# ft_irc — Internet Relay Chat

## Description

**ft_irc** is an IRC server written from scratch in **C++98**. It listens on a TCP port, requires a connection password, and lets real IRC clients connect to it, authenticate, chat in channels and exchange private messages.

The goal of the project is to understand how an Internet standard protocol works at a low level: sockets, non-blocking I/O, multiplexing with a single `poll()`, stream parsing (partial packets) and the IRC message grammar and numeric replies.

### Overview

- Single-process, single-threaded server. **No forking**, all file descriptors are non-blocking.
- **One single `poll()`** drives everything: accepting new connections, reading and writing on every client.
- Per-client input and output buffers: commands split across several packets are reassembled before being executed, and replies are queued and flushed only when the socket is writable (`POLLOUT`).
- Channels with regular users and operators.
- Bonus: a file-sharing bot that sends files to users through **DCC SEND**.

### Features

| Area | Supported |
|---|---|
| Registration | `CAP` (`LS`, `LIST`, `REQ`, `END`), `PASS`, `NICK`, `USER` |
| Messaging | `PRIVMSG` to a nickname or to a channel (several comma-separated targets allowed) |
| Channels | `JOIN` (with optional keys), automatic join to `#Welcome` after registration |
| Operator commands | `KICK`, `INVITE`, `TOPIC`, `MODE` |
| Channel modes | `i` (invite-only), `t` (topic restricted to operators), `k` (channel key), `o` (operator privilege), `l` (user limit) |
| Session | `QUIT` |
| Bonus | File-transfer bot (`LIST`, `GET <file>`) over DCC |

Not implemented (out of scope for the subject): server-to-server communication, `PART`, `WHO`, IPv6 (the server listens on IPv4).

## Instructions

### Requirements

- A Unix-like OS (Linux or macOS)
- `c++` compiler with C++98 support
- `make`
- Optional, for tests: `bash`, `nc` (netcat), `grep`; `valgrind` for `make runv`

### Compilation

```bash
make          # builds ./ircserv
make bonus    # builds ./ircserv and the bot in bot_bonus/
make clean    # removes object files (server and bot)
make fclean   # removes object files and binaries
make re       # fclean + all
```

The code is compiled with `c++ -Wall -Wextra -Werror -std=c++98`. The Makefile does not relink unnecessarily.

The server name shown in replies (default `irc.local` when built through the Makefile) can be changed with the `SERVER_NAME` variable:

```bash
make re SERVER_NAME=irc.example.org
```

### Execution

```bash
./ircserv <port> <password>
```

- `port`: listening port, between 1 and 65535.
- `password`: connection password (non-empty, printable characters only).

Example:

```bash
./ircserv 6667 secret
```

Shortcuts defined in the Makefile (defaults: host `127.0.0.1`, port `6667`, password `secret`; they can be overridden, e.g. `make run PORT=7000 PASSWORD=abc`):

```bash
make run      # builds and runs the server
make runv     # builds and runs the server under valgrind
```

The server stops cleanly with `Ctrl+C` (`SIGINT`). `SIGPIPE` is ignored so a client disconnecting mid-write never crashes the server.

### Connecting with a client

Use any IRC client (our reference client: `<reference client>`) and point it to the server with the password:

```
/connect 127.0.0.1 6667 secret
```

Registration is completed when the client has sent `PASS`, `NICK`, `USER` and `CAP END`. Clients that negotiate capabilities do this automatically. After registering, the user automatically joins the `#Welcome` channel.

Connecting with `nc` (note the `-C` flag so lines end in `\r\n`):

```bash
nc -C 127.0.0.1 6667
PASS secret
NICK alice
USER alice 0 * :Alice
CAP END
JOIN #42
PRIVMSG #42 :Hello everyone!
```

To check that partial data is handled correctly, send a command in several pieces with `Ctrl+D` in `nc`:

```bash
nc -C 127.0.0.1 6667
com^Dman^Dd
```

### Commands

| Command | Usage | Notes |
|---|---|---|
| `CAP` | `CAP <LS\|LIST\|REQ\|END>` | No capabilities are offered (`LS`/`LIST` return an empty list, `REQ` is answered with `NAK`). `CAP END` finishes registration. |
| `PASS` | `PASS <password>` | Must match the server password. A wrong password closes the connection. |
| `NICK` | `NICK <nickname>` | Up to 9 characters, cannot start with `#`, `:` or `&`. Must be unique. |
| `USER` | `USER <username> ... :<realname>` | |
| `JOIN` | `JOIN <#channel>{,<#channel>} [<key>{,<key>}]` | Checks invite-only, key and user limit. |
| `PRIVMSG` | `PRIVMSG <target>{,<target>} :<message>` | Target is a nickname or a channel. |
| `TOPIC` | `TOPIC <#channel> [:<topic>]` | Without a topic, it shows the current one. |
| `KICK` | `KICK <#channel> <nickname> [:<reason>]` | Operators only. |
| `INVITE` | `INVITE <nickname> <#channel>` | Operators only. |
| `MODE` | `MODE <#channel> [+/-modes] [parameters]` | Without modes, returns the current channel modes. |
| `QUIT` | `QUIT [:<reason>]` | Notifies the channels the user was in. |

Channel modes:

| Mode | Effect | Parameter |
|---|---|---|
| `+i` / `-i` | Set/remove invite-only | — |
| `+t` / `-t` | Set/remove topic restriction to operators | — |
| `+k` / `-k` | Set/remove the channel key | `<key>` when setting |
| `+o` / `-o` | Give/take operator privilege | `<nickname>` |
| `+l` / `-l` | Set/remove the user limit | `<limit>` when setting (positive integer) |

Errors and replies use the standard IRC numerics (e.g. `401`, `403`, `421`, `433`, `461`, `464`, `471`, `473`, `475`, `482`).

### Bonus: file bot

The bot connects to the server as a regular client and offers the files stored in a directory. Files are sent to the requester with **DCC SEND**.

```bash
make bonus                 # builds the server and the bot
make run_bot               # runs the bot with the Makefile defaults
```

or directly:

```bash
./bot_bonus/<binary> <host> <port> <password> [nick] [storage_dir]
```

(`storage_dir` defaults to `./botfiles`.) The binary is `bot_bonus/ircBot` when built from the root Makefile, and `bot_bonus/BotBonus` when built from inside `bot_bonus/`.

Talk to the bot with a private message:

```
/msg <botnick> LIST          # lists the available files
/msg <botnick> GET <file>    # the bot offers the file through DCC SEND
```

The bot validates file names (no path traversal) and only sends regular files. The user's client must accept the DCC transfer.

### Tests

A regression script based on `nc` is included. With the server running:

```bash
./test_irc.sh [HOST] [PORT] [PASSWORD]
# example
./test_irc.sh 127.0.0.1 6667 secret
```

It opens three clients (alice, bob and charlie) and checks, among others: registration, `JOIN`, `TOPIC`, `PRIVMSG`, `INVITE`, `KICK`, every `MODE` (`+i`, `+t`, `+o`, `+k`, `+l`, mode query and error handling), unknown commands and `QUIT`. Each check is printed as `[PASS]` or `[FAIL]` and a summary is shown at the end. The `DELAY` environment variable (seconds, default `1`) controls the wait between steps.

## Technical choices

### Project structure

```
.
├── Makefile
├── main.cpp                 # entry point: Config -> Server -> run()
├── include/
│   ├── Config.hpp           # argument validation and signal setup
│   ├── Server.hpp           # poll loop, clients and channels
│   ├── Socket.hpp           # one connected client (buffers, state)
│   ├── Channel.hpp          # members, operators, modes
│   ├── Parser.hpp           # raw line -> Message
│   ├── Message.hpp          # prefix, command, params, trailing
│   ├── ACommand.hpp         # abstract command + concrete commands
│   ├── Replies.hpp          # IRC numeric replies
│   └── *Exception.hpp       # IRCException, ServerException, ClientException
├── src/                     # implementation of the classes above
├── bot_bonus/               # BotBonus + DccSender + Makefile
└── test_irc.sh              # nc-based regression tests
```

### Design

- **`Config`**: validates `<port>` and `<password>` and installs the signal handlers (`SIGINT` triggers a graceful shutdown, `SIGPIPE` is ignored).
- **`Server`**: owns the listening socket, the map of clients (`fd -> Socket*`) and the map of channels. Its `run()` loop builds the `pollfd` array on each iteration, calls `poll()` once, accepts new clients and dispatches events. Clients flagged as closing are removed once their pending output has been flushed.
- **`Socket`**: represents a connected client. It keeps the registration state, an input buffer (data is accumulated until a full line ending in `\n` is available) and an output buffer (flushed when the socket is writable). Lines longer than 512 bytes are rejected with `417`.
- **`Parser` / `Message`**: parse an IRC line into prefix, command (normalized to upper case), parameters and trailing part.
- **`ACommand`**: abstract base class; each command (`CapCommand`, `PassCommand`, `NickCommand`, `UserCommand`, `JoinCommand`, `PrivmsgCommand`, `QuitCommand`, `TopicCommand`, `ModeCommand`, `KickCommand`, `InviteCommand`) implements `execute()`. Before registration only `CAP`, `PASS`, `NICK` and `USER` are accepted.
- **`Channel`**: stores members with their operator flag, the invited users and the channel modes (key, limit, invite-only, topic restriction). Empty channels are deleted automatically.
- **Exceptions**: IRC errors are thrown as exceptions carrying the numeric code and are converted into replies in one place, keeping the command code short.

### Robustness

- The server never relies on `errno` after `recv`/`send` to decide what to do next, and every `recv`/`send` is only done after `poll()` reports the descriptor as ready.
- If the process runs out of file descriptors (`EMFILE`/`ENFILE`), a spare descriptor is released to accept the pending connection, answer with `ERROR :Closing Link: ... (Server is full)` and close it.
- Exceptions raised while handling one client only disconnect that client; the server keeps running.
- `SIGINT` stops the loop and the destructors free every client and channel.

## Resources

### References

- [RFC 1459 — Internet Relay Chat Protocol](https://datatracker.ietf.org/doc/html/rfc1459)
- [RFC 2810 — IRC: Architecture](https://datatracker.ietf.org/doc/html/rfc2810)
- [RFC 2811 — IRC: Channel Management](https://datatracker.ietf.org/doc/html/rfc2811)
- [RFC 2812 — IRC: Client Protocol](https://datatracker.ietf.org/doc/html/rfc2812)
- [Modern IRC Client Protocol](https://modern.ircdocs.horse/)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- `man 2 poll`, `man 2 socket`, `man 2 bind`, `man 2 listen`, `man 2 accept`, `man 2 recv`, `man 2 send`, `man 2 fcntl`
- [DCC protocol reference](https://modern.ircdocs.horse/dcc.html)

### Use of AI

<!-- Fill in honestly: which tasks and which parts of the project AI was used for. -->

AI tools were used as a support for learning and review, not as a replacement for our own work. Everything described below was reviewed, tested and is understood by the team:

- *Learning and planning:* `<e.g. explaining poll() and non-blocking I/O, the IRC grammar and numeric replies, discussing class design>`
- *Testing:* `<e.g. ideas for edge cases and for the nc-based regression script>`
- *Documentation:* `<e.g. help drafting and structuring this README>`
- *Code:* `<list the files or parts, if any, where AI suggestions were used, and what was changed>`

## Authors

- `eduaserr`
- `sscheini`
- `<login3>`
