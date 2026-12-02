# Computer Networks - Assignment 1
## Institute of Space Technology

### Team Members
- Khalil ur Rehman — 220201049
- Dua Fatima — 250901042

The full report is in [`report/CN_Assignment1_Report.pdf`](report/CN_Assignment1_Report.pdf).

---

## Overview
This project implements all tutorials from the Network Programming in C++ Lab Manual, plus the multi-user chat system assignment (Section 11).

All code runs on **Linux/macOS (g++)** and **Windows (MSVC/MinGW)** using a single source file per program, with the portable socket layer `net.hpp`.

---

## Files

| File | Description | Tutorial |
|------|-------------|----------|
| `net.hpp` | Portable socket layer for Windows and Linux | 3 |
| `daytime_server.cpp` | Sends date/time to each client, then closes | 1 |
| `daytime_client.cpp` | Connects to daytime server, prints the time | 2 |
| `echo_server.cpp` | Echoes back every byte received (iterative) | 4 |
| `echo_client.cpp` | Sends lines to echo server, shows the echo | 4 |
| `web_server.cpp` | Static HTTP/1.0 web server with safe paths | 5 |
| `frame_server.cpp` | Length-prefixed message echo (uppercase) | 6 |
| `frame_client.cpp` | Sends words as length-prefixed messages | 6 |
| `thread_server.cpp` | Multi-threaded frame server | 8 |
| `select_server.cpp` | Single-threaded echo server using select() | 9 |
| `chat_server.cpp` | **Multi-user chat server (Assignment)** | 11 |
| `chat_client.cpp` | **Multi-user chat client (Assignment)** | 11 |
| `www/` | Web content folder for web_server | 5 |

---

## How to Build

### Linux / macOS (g++)
```bash
# All tutorial programs
g++ -std=c++17 -Wall -Wextra -o daytime_server daytime_server.cpp
g++ -std=c++17 -Wall -Wextra -o daytime_client daytime_client.cpp
g++ -std=c++17 -Wall -Wextra -o echo_server echo_server.cpp
g++ -std=c++17 -Wall -Wextra -o echo_client echo_client.cpp
g++ -std=c++17 -Wall -Wextra -o web_server web_server.cpp
g++ -std=c++17 -Wall -Wextra -o frame_server frame_server.cpp
g++ -std=c++17 -Wall -Wextra -o frame_client frame_client.cpp
g++ -std=c++17 -Wall -Wextra -pthread -o thread_server thread_server.cpp
g++ -std=c++17 -Wall -Wextra -o select_server select_server.cpp

# Assignment - Chat system
g++ -std=c++17 -Wall -Wextra -o chat_server chat_server.cpp
g++ -std=c++17 -Wall -Wextra -pthread -o chat_client chat_client.cpp
```

### Windows (MinGW)
Add `-lws2_32` to each command. For thread programs, use MinGW-w64 with posix threads.

### Windows (MSVC)
Use `cl /std:c++17 /EHsc filename.cpp` for each file. The `#pragma comment(lib)` in `net.hpp` links `ws2_32.lib` automatically.

---

## How to Run

### Tutorial 1 - Daytime Server
```bash
# Terminal 1
./daytime_server 1313

# Terminal 2
nc 127.0.0.1 1313
# or
./daytime_client 127.0.0.1 1313
```

### Tutorial 4 - Echo Server
```bash
# Terminal 1
./echo_server 5000

# Terminal 2
./echo_client 127.0.0.1 5000
# Type text and press Enter to see the echo
```

### Tutorial 5 - Web Server
```bash
./web_server 8080 www
# Open http://localhost:8080/ in a browser
```

### Tutorial 6 - Frame Server
```bash
# Terminal 1
./frame_server 5001

# Terminal 2
./frame_client 127.0.0.1 5001 one two three
# Server returns: ONE, TWO, THREE
```

### Tutorial 8 - Thread Server
```bash
./thread_server 5001
# Connect multiple clients simultaneously
```

### Tutorial 9 - Select Server
```bash
./select_server 5000
# Connect multiple nc clients simultaneously
```

### Assignment - Chat System
```bash
# Terminal 1 - Start server
./chat_server 6000

# Terminal 2 - Start client 1
./chat_client 127.0.0.1 6000

# Terminal 3 - Start client 2
./chat_client 127.0.0.1 6000
```

**Chat commands:**
- `/nick NAME` - Change your display name (1-16 chars: letters, digits, underscore)
- `/who` - List all connected users
- `/quit` - Disconnect from the server
- Any other text is sent as a chat message to all other users

---

## Chat System Requirements Checklist

| # | Requirement | Status |
|---|-------------|--------|
| R1 | Server accepts up to 60 clients at the same time | PASS |
| R2 | Server uses one thread and select() | PASS |
| R3 | Each client gets a default name (user1, user2, ...) | PASS |
| R4 | Chat text goes to all other clients with sender name | PASS |
| R5 | /nick NAME changes name (1-16 chars, unique) | PASS |
| R6 | /who shows all connected clients | PASS |
| R7 | /quit closes the connection | PASS |
| R8 | Server tells all clients when a client joins or leaves | PASS |
| R9 | Server handles partial lines and merged lines | PASS |
| R10 | Client shows incoming text while user types | PASS |
| R11 | Source code uses net.hpp only, no #ifdef | PASS |

---

## Test Results

### Daytime Server + Client
```
$ ./daytime_server 1313
Daytime server on port 1313. Press Ctrl+C to stop.
Client 127.0.0.1:60425

$ ./daytime_client 127.0.0.1 1313
Thu Nov 26 01:08:45 2026
```

### Echo Server + Client
```
$ ./echo_server 5003
Echo server on port 5003
Client 127.0.0.1:60439 connected

$ echo "hello from nc" | nc 127.0.0.1 5003
hello from nc
```

### Web Server
```
$ ./web_server 8080 www
Web server: http://localhost:8080/

$ curl http://localhost:8080/
<!DOCTYPE html>... (index.html content)

$ curl -i http://localhost:8080/missing.html
HTTP/1.0 404 Not Found

$ curl --path-as-is -i "http://localhost:8080/../web_server.cpp"
HTTP/1.0 400 Bad Request     (path traversal blocked)
```

### Frame Server + Client
```
$ ./frame_server 5001
Frame server on port 5001
Got 3 bytes
Got 3 bytes
Got 5 bytes

$ ./frame_client 127.0.0.1 5001 one two three
Reply: ONE
Reply: TWO
Reply: THREE
```

### Chat System
```
$ ./chat_server 6000
Chat server on port 6000. Press Ctrl+C to stop.
user1 connected from 127.0.0.1:60441
user2 connected from 127.0.0.1:60443

# Client 1 (user1):
Welcome user1! Type /nick NAME, /who, /quit
user2 joined
user1 is now Anna
Anna: Hello everyone    (from client 2's view)
Users: Anna Omar

# Client 2 (user2):
Welcome user2! Type /nick NAME, /who, /quit
user2 is now Omar
Omar: Hi Anna!          (from client 1's view)
Anna left
```
