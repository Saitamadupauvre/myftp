# myftp

A multi-client FTP server implemented from scratch in C++.

> This is a school project completed as part of my Bachelor's coursework in Computer Science at Epitech.

## About

myftp implements an FTP-protocol server capable of handling multiple simultaneous client connections: authentication (`LoginCommand`), file transfers (`TransferCommand`), file actions (`FileActionCommand`), and other standard FTP verbs, all parsed through a dedicated command parser (`CommandParser`, `Parser`) and dispatched through a command-handler layer. Connection multiplexing is handled with `poll()` (`PollManager`), and process/session management is isolated in its own module (`ProcessManager`).

## What I did

Solo project. I designed and implemented the whole server: the socket layer, the `poll`-based event loop for handling many clients concurrently, the FTP command parser and dispatcher, and the file-system path resolution logic.

## Skills

- Network programming in C++ (raw sockets, `poll()`-based I/O multiplexing)
- Implementing an application-layer protocol (FTP) from its specification
- Concurrent client-session management
- Command-pattern architecture for protocol dispatch
- Systems programming (process/session handling, filesystem interaction)

## Build & run

```sh
make
./myftp <port>
```

## Tech stack

C++ · POSIX sockets · `poll()` · Makefile
