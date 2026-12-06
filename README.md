# PrintQueue – Multi-Client Printer Job Scheduling System

## Project Overview

PrintQueue is a multi-client printer job scheduling system developed using C and TCP socket programming. It allows multiple clients to submit print requests to a centralized server, which manages and processes print jobs using a First-In, First-Out (FIFO) scheduling mechanism.

The system simulates printer operations without requiring a physical printer. It also provides job monitoring, cancellation of pending jobs, and persistent storage of print records.

## Problem Statement

In an environment where multiple users share a printer, managing print requests efficiently can be challenging. PrintQueue addresses this problem by providing a centralized server that receives requests from multiple clients, maintains an organized print queue, and processes jobs in FIFO order.

## Objectives

- Implement client-server communication using TCP sockets.
- Allow multiple clients to submit print requests.
- Maintain print jobs using FIFO scheduling.
- Simulate automatic printer processing.
- Provide job status monitoring.
- Allow cancellation of pending print jobs.
- Store job information for persistence across server restarts.

## Technologies Used

- **Programming Language:** C
- **Communication Protocol:** TCP/IP
- **Socket Library:** Windows Winsock
- **Multithreading:** Windows CreateThread API
- **Compiler:** GCC (MinGW/MSYS2)
- **IDE:** Visual Studio Code
- **Storage:** File handling using text files

## Features

1. **Client-Server Communication:** Clients communicate with the centralized server through TCP sockets.
2. **Multiple Client Support:** The server handles client connections using separate threads.
3. **Print Job Submission:** Clients can submit document names as print requests.
4. **FIFO Scheduling:** Jobs are processed in the order they are submitted.
5. **Automatic Print Simulation:** A background printer thread simulates the printing process.
6. **Job Status Monitoring:** Users can check whether a job is Pending, Printing, Completed, or Cancelled.
7. **Job Cancellation:** Pending jobs can be cancelled before printing begins.
8. **Persistent Storage:** Job records are saved in `data/jobs.txt` and loaded when the server restarts.

## Project Structure

```text
PrintQueue/
│
├── client/
│   └── client.c
│
├── server/
│   └── server.c
│
├── data/
│   └── jobs.txt
│
├── .gitignore
└── README.md
```

## How to Run the Project

### Prerequisites

- Windows operating system
- GCC compiler (MinGW/MSYS2)
- Visual Studio Code
- Git (optional)

### Step 1: Open the Project

Open the PrintQueue folder in Visual Studio Code.

### Step 2: Configure GCC

Add the GCC compiler directory to PowerShell:

```powershell
$env:Path += ";C:\msys64\ucrt64\bin"
```

### Step 3: Compile the Server

```powershell
gcc server\server.c -o server.exe -lws2_32
```

### Step 4: Compile the Client

```powershell
gcc client\client.c -o client.exe -lws2_32
```

### Step 5: Start the Server

Open a PowerShell terminal in the project directory and run:

```powershell
.\server.exe
```

The server starts listening for client connections on TCP port **8080**.

### Step 6: Start the Client

Open another PowerShell terminal in the same project directory and run:

```powershell
.\client.exe
```

Multiple client instances can be started in separate terminals to demonstrate concurrent client connections.

## Client Operations

The client provides the following menu:

| Option | Operation |
|---|---|
| 1 | Submit Print Job |
| 2 | View Print Queue |
| 3 | Check Job Status |
| 4 | Cancel Print Job |
| 5 | Exit |

## Job Status

| Status | Description |
|---|---|
| Pending | Job is waiting in the queue. |
| Printing | Job is currently being processed. |
| Completed | Simulated printing is finished. |
| Cancelled | Job was cancelled before printing began. |

## Working Principle

1. The client establishes a TCP connection with the server.
2. The client submits a print request containing the document name.
3. The server assigns a unique job ID.
4. The job is added to the FIFO print queue.
5. A background printer thread selects pending jobs and simulates printing.
6. Clients can view the queue and check job statuses.
7. Pending jobs can be cancelled.
8. Job records are saved in a text file for future retrieval.

## Learning Outcomes

This project demonstrates practical implementation of:

- TCP socket programming.
- Client-server architecture.
- Multithreading and concurrent client handling.
- FIFO scheduling and queue management.
- Thread synchronization.
- File handling and persistent storage.

## Limitations

- Printing is simulated in software; no physical printer is required.
- The application is developed for Windows using Winsock.
- The system uses a text file for storing job records.

## Conclusion

PrintQueue successfully demonstrates a centralized multi-client printer job scheduling system using TCP socket programming in C. It combines FIFO scheduling, multithreading, job status monitoring, cancellation, and persistent storage to provide an organized approach to managing print requests.

The project provides practical experience with network communication, socket programming, synchronization, and concurrent processing.

## Author

**Manya B. M.**

GitHub: [manyabm23082006-dev](https://github.com/manyabm23082006-dev)

## Repository

[PrintQueue – GitHub Repository](https://github.com/manyabm23082006-dev/PrintQueue)
