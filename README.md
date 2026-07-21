# 🚀 AegisProxy - Custom HTTP/HTTPS Network Proxy Server

> A multithreaded HTTP/HTTPS forward proxy server built from scratch in **C++** using the **Winsock API**, demonstrating core **Computer Networks**, **Operating Systems**, and **Socket Programming** concepts.

---

## 📖 Overview

AegisProxy is a forward proxy server that accepts HTTP and HTTPS client requests, forwards them to destination servers, and relays responses back to clients.

The project was developed to gain a deep understanding of:

* TCP Socket Programming
* HTTP/HTTPS Protocols
* DNS Resolution
* HTTPS CONNECT Tunneling
* Multithreaded Server Design
* Thread Synchronization
* Logging
* LRU Cache Design

Unlike high-level networking libraries, this project directly uses the **Winsock API** to implement the complete networking workflow.

---

# ✨ Features

* ✅ TCP Server using Winsock
* ✅ HTTP Request Parsing
* ✅ DNS Resolution (`getaddrinfo()`)
* ✅ HTTP Request Forwarding
* ✅ HTTP Response Forwarding
* ✅ HTTPS CONNECT Support
* ✅ TLS Tunnel Forwarding
* ✅ Domain Blacklisting
* ✅ Multithreaded Client Handling
* ✅ Thread-safe Logging
* ✅ LRU Cache Architecture
* ✅ Tested using curl

---

# 🏗️ Project Architecture

```text
                 Client
                    │
                    │ HTTP / HTTPS
                    ▼
          +----------------------+
          |     AegisProxy       |
          |----------------------|
          | Request Parsing      |
          | DNS Resolution       |
          | Blacklist Checking   |
          | Logging              |
          | HTTPS Tunnel         |
          | LRU Cache            |
          +----------------------+
                    │
                    ▼
           Destination Server
```

---

# 🔄 Project Workflow

```
Client

↓

Accept Connection

↓

Receive Request

↓

Parse Host Header

↓

Blacklist Check

↓

DNS Resolution

↓

Connect Destination

↓

Forward Request

↓

Receive Response

↓

(Optional Cache)

↓

Return Response

↓

Close Connection
```

For HTTPS:

```
Client

↓

CONNECT Request

↓

Proxy

↓

HTTP/1.1 200 Connection Established

↓

TLS Tunnel

↓

Encrypted Traffic Forwarding
```

---

# 🛠️ Technologies Used

| Category        | Technology                         |
| --------------- | ---------------------------------- |
| Language        | C++17                              |
| Networking      | Winsock2                           |
| Protocols       | TCP, HTTP, HTTPS                   |
| DNS             | getaddrinfo()                      |
| Concurrency     | std::thread                        |
| Synchronization | std::mutex                         |
| Data Structures | unordered_map, unordered_set, list |
| Testing         | curl                               |

---

# 📂 Project Structure

```
AegisProxy/

│── server.cpp
│── domains.txt
│── README.md
│── .gitignore
│── LICENSE

├── docs/
│     └── Project_Documentation.pdf

├── screenshots/

└── output/
```

---

# ⚙️ Build Instructions

### Clone Repository

```bash
git clone https://github.com/YOUR_USERNAME/AegisProxy.git

cd AegisProxy
```

### Compile

Using MSYS2 Clang64

```bash
clang++ server.cpp -std=c++17 -lws2_32 -o server.exe
```

### Run

```bash
./server.exe
```

Server starts on

```
localhost:8080
```

---

# 🧪 Testing

## HTTP

```bash
curl -H "Host: example.com" http://127.0.0.1:8080
```

---

## HTTPS CONNECT

```bash
curl -x http://127.0.0.1:8080 https://www.google.com -v
```

---

## Blacklist

Add a domain inside

```
domains.txt
```

Example

```
example.com
```

The proxy returns

```
HTTP 403 Forbidden
```

---

# 🧠 Key Concepts Demonstrated

### Computer Networks

* TCP Socket Programming
* DNS Resolution
* HTTP Protocol
* HTTPS Protocol
* CONNECT Method
* TLS Tunnel
* Forward Proxy
* Client-Server Architecture

### Operating Systems

* Multithreading
* Thread Synchronization
* Mutex
* Critical Section
* File I/O
* Resource Management

### Data Structures

* unordered_map
* unordered_set
* Doubly Linked List
* LRU Cache

---

# 📈 Implemented Features

| Feature              | Status |
| -------------------- | ------ |
| Create TCP Server    | ✅      |
| Accept Clients       | ✅      |
| Receive HTTP Request | ✅      |
| Parse Host Header    | ✅      |
| DNS Resolution       | ✅      |
| Connect Destination  | ✅      |
| Forward Request      | ✅      |
| Receive Response     | ✅      |
| Send Response        | ✅      |
| Multithreading       | ✅      |
| Domain Blacklist     | ✅      |
| HTTPS CONNECT        | ✅      |
| HTTPS Tunnel         | ✅      |
| Logging              | ✅      |
| LRU Cache Framework  | ✅      |

---

# 💡 Future Improvements

* HTTP Response Cache with Full HTTP Parsing
* Thread Pool
* Configuration File
* Rate Limiting
* Authentication
* Bandwidth Monitoring
* IPv6 Support

---

# 📚 Learning Outcomes

This project helped develop practical understanding of:

* Socket Programming
* TCP/IP Networking
* HTTP & HTTPS
* DNS Resolution
* Concurrent Programming
* Synchronization
* System Design
* C++ STL
* Computer Networks
* Operating Systems

---

# 👨‍💻 Author

**Rakesh Kumar Dhakharwal**

Electronics & Communication Engineering
Malaviya National Institute of Technology Jaipur

---

# 📄 License

This project is licensed under the MIT License.
