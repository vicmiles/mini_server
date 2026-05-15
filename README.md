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
```

When a client sends a message, the server forwards it to all other clients with the format:
```text
client <id>: <message>
```
If a message contains multiple lines, each line receives its own prefix.
When a client disconnects, the server broadcasts:
```text
server: client <id> just left
```

## Project Structure
```
.
├── mini_serv.c
└── README.md
```

## Compilation
Compile the program with:
```
gcc -Wall -Wextra -Werror mini_serv.c -o mini_serv
```

## Usage
Run the server with a port number:
```
./mini_serv 8081
```

The server will start listening on:
```
127.0.0.1:8081
```

If no port is provided, the program prints:
```
Wrong number of arguments
```
and exits with status code 1.

## Testing with netcat
Open one terminal and start the server:
```
./mini_serv 8081
```
Open another terminal and connect the first client:
```
nc 127.0.0.1 8081
```
Open a third terminal and connect the second client:
```
nc 127.0.0.1 8081
```
The first client should receive:
```
server: client 1 just arrived
```
Now type a message in the first client:
```
hello
```
The second client should receive:
```
client 0: hello
```
If the second client sends:
```
hi
```
The first client should receive:
```
client 1: hi
```
Example with Multiple Lines
If one client sends:
```
one
two
three
```
Other clients will receive:
```
client 0: one
client 0: two
client 0: three
```
## Disconnecting a Client
When a client disconnects, all remaining clients receive:
```
server: client <id> just left
```
For example:
```
server: client 1 just left
```

## The server stores:
- active file descriptors in an fd_set
- client IDs in an integer array
- unfinished client messages in a per-client buffer
This is necessary because TCP does not guarantee that a complete message will arrive in a single recv() call.
For example, a client message may arrive as:
```
hel
```
and later:
```
lo\n
```
The server joins these chunks and sends the message only when a newline character is received.
