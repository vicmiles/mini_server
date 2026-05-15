# mini_serv

`mini_serv` is a small TCP chat server written in C.

This project is part of the 42 School exam practice.  
The server listens on `127.0.0.1` and allows multiple clients to connect and exchange messages with each other.

## Features

- Listens only on `127.0.0.1`
- Accepts a port number as a command-line argument
- Handles multiple clients using `select()`
- Assigns a unique ID to each connected client
- Notifies existing clients when a new client connects
- Notifies remaining clients when a client disconnects
- Broadcasts client messages to all other connected clients
- Adds the correct prefix before every message line
- Supports messages received in multiple chunks
- Supports several messages received in one `recv()` call
- Handles memory cleanup on client disconnect
- Uses only allowed system calls and functions from the assignment

## How It Works

The server uses `select()` to monitor all active file descriptors:

- the main server socket
- all connected client sockets

When a new client connects, the server accepts the connection, assigns an ID, and broadcasts:

```text
server: client <id> just arrived
