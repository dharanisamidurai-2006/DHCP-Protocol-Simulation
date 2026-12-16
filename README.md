# Simulation of DHCP Protocol and Dynamic IP Address Allocation

## 📌 Project Overview

This project simulates the **Dynamic Host Configuration Protocol (DHCP)** using C programming and Windows Socket Programming (Winsock). It demonstrates how a DHCP server dynamically assigns unique IP addresses to multiple clients without requiring manual configuration.

The system supports multiple simultaneous client requests using **Multithreading** and prevents IP address conflicts through **Critical Section synchronization**. It also manages IP allocation, release, and lease expiration to ensure efficient utilization of available IP addresses.

## 🎯 Objectives

- To simulate the working of the DHCP protocol.
- To automatically allocate IP addresses to multiple clients.
- To handle multiple client requests simultaneously.
- To prevent duplicate IP address allocation.
- To manage IP address availability using lease time.
- To release and reuse IP addresses efficiently.

## ⚙️ Features

- **Dynamic IP Allocation:** Automatically assigns available IP addresses to clients.
- **Multithreading:** Handles multiple client connections simultaneously using separate threads.
- **Critical Section:** Protects the shared IP pool and prevents duplicate IP allocation.
- **IP Pool Management:** Maintains a pool of 20 IP addresses.
- **Lease Management:** Automatically releases IP addresses when their lease expires.
- **IP Release:** Allows clients to release their assigned IP addresses.
- **Availability Check:** Notifies clients when no IP addresses are available.

## 🔄 DHCP Working Process

The project simulates the four major DHCP communication steps:

1. **DHCPDISCOVER:** Client requests an IP address from the server.
2. **DHCPOFFER:** Server offers an available IP address.
3. **DHCPREQUEST:** Client requests the offered IP address.
4. **DHCPACK:** Server confirms the IP address allocation.

Additional operations include DHCPRELEASE and lease expiration.

## 🛠️ Technologies Used

- **Programming Language:** C
- **IDE:** Visual Studio Code
- **Compiler:** GCC (MSYS2)
- **Networking Library:** Winsock
- **Threading:** Windows CreateThread API
- **Synchronization:** Windows Critical Section
- **Operating System:** Windows

## 🖥️ Project Configuration

- Server Port: 8080
- IP Address Range: 192.168.1.100 – 192.168.1.119
- Maximum IP Pool Size: 20
- Lease Duration: 60 Seconds
- Client Handling: Multithreading

## ▶️ How to Run the Project

**1. Compile the DHCP Server**

```bash
gcc dhcp_server.c -o dhcp_server.exe -lws2_32
```

**2. Compile the DHCP Client**

```bash
gcc dhcp_client.c -o dhcp_client.exe -lws2_32
```

**3. Start the Server**

```powershell
.\dhcp_server.exe
```

**4. Run the Clients**

Open separate terminals and execute:

```powershell
.\dhcp_client.exe
```

Enter different Client IDs to simulate multiple devices requesting IP addresses.

## 📊 Expected Output

Each client receives a unique IP address from the available pool.

Example:

| Client | Allocated IP Address |
|---|---|
| Client 1 | 192.168.1.100 |
| Client 2 | 192.168.1.101 |
| Client 3 | 192.168.1.102 |

When all 20 addresses are allocated, additional clients receive a notification that no IP address is available. Released or expired addresses can be allocated again.

## 📚 Learning Outcomes

- Understanding DHCP protocol communication.
- Learning socket programming in C.
- Implementing multithreading in Windows.
- Understanding synchronization and critical sections.
- Managing shared resources safely.
- Learning dynamic IP allocation and lease management.

## ⚠️ Note

This project is an educational simulation of DHCP communication. It uses TCP sockets on port 8080 for client-server communication. Actual DHCP generally uses UDP ports 67 and 68.

## 👩‍💻 Project Type

Computer Networks Mini Project

**Project Title:** Simulation of DHCP Protocol and Dynamic IP Address Allocation
