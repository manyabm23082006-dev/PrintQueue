
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#define PORT 8080
#define MAX_JOBS 100
#define BUFFER_SIZE 8192

typedef struct {
    int id;
    char filename[100];
    char status[20];
} PrintJob;

PrintJob jobs[MAX_JOBS];
int job_count = 0;
int next_id = 1;

CRITICAL_SECTION queue_lock;

/* Save all jobs to the file */
void save_jobs() {
    FILE *fp = fopen("data/jobs.txt", "w");

    if (fp == NULL) {
        printf("Could not save jobs.txt\n");
        return;
    }

    for (int i = 0; i < job_count; i++) {
        fprintf(fp, "%d|%s|%s\n",
                jobs[i].id,
                jobs[i].filename,
                jobs[i].status);
    }

    fclose(fp);
}

/* Load previously saved jobs */
void load_jobs() {
    FILE *fp = fopen("data/jobs.txt", "r");

    if (fp == NULL)
        return;

    char line[256];

    while (fgets(line, sizeof(line), fp) != NULL
           && job_count < MAX_JOBS) {

        PrintJob job;

        if (sscanf(line, "%d|%99[^|]|%19[^\n]",
                   &job.id, job.filename,
                   job.status) == 3) {

            /* Resume interrupted printing jobs */
            if (strcmp(job.status, "Printing") == 0)
                strcpy(job.status, "Pending");

            jobs[job_count++] = job;

            if (job.id >= next_id)
                next_id = job.id + 1;
        }
    }

    fclose(fp);
}

/* Background FIFO printer */
DWORD WINAPI printer_worker(LPVOID param) {
    while (1) {
        int index = -1;

        EnterCriticalSection(&queue_lock);

        /* Find the earliest pending job */
        for (int i = 0; i < job_count; i++) {
            if (strcmp(jobs[i].status, "Pending") == 0) {
                index = i;
                strcpy(jobs[i].status, "Printing");
                save_jobs();
                break;
            }
        }

        if (index >= 0) {
            printf("\n================================\n");
            printf("       SIMULATED PRINTER\n");
            printf("================================\n");
            printf("Job ID: %d\n", jobs[index].id);
            printf("Document: %s\n", jobs[index].filename);
            printf("Status: Printing\n");
        }

        LeaveCriticalSection(&queue_lock);

        if (index >= 0) {
            Sleep(30000);

            EnterCriticalSection(&queue_lock);

            strcpy(jobs[index].status, "Completed");
            save_jobs();

            printf("Job ID %d completed successfully!\n",
                   jobs[index].id);

            LeaveCriticalSection(&queue_lock);
        }
        else {
            Sleep(500);
        }
    }

    return 0;
}

/* Process each client request */
DWORD WINAPI handle_client(LPVOID param) {
    SOCKET client = (SOCKET)(uintptr_t)param;

    char request[BUFFER_SIZE] = {0};
    char response[BUFFER_SIZE] = {0};

    int received = recv(client, request,
                        sizeof(request) - 1, 0);

    if (received <= 0) {
        closesocket(client);
        return 0;
    }

    request[received] = '\0';
    request[strcspn(request, "\r\n")] = '\0';

    EnterCriticalSection(&queue_lock);

    if (strncmp(request, "SUBMIT:", 7) == 0) {
        char *filename = request + 7;

        if (strlen(filename) == 0 ||
            strchr(filename, '|') != NULL ||
            job_count >= MAX_JOBS) {

            strcpy(response, "ERROR: Invalid filename or queue is full.");
        }
        else {
            PrintJob *job = &jobs[job_count];

            job->id = next_id++;

            snprintf(job->filename, sizeof(job->filename),
                     "%s", filename);

            strcpy(job->status, "Pending");

            job_count++;
            save_jobs();

            snprintf(response, sizeof(response),
                     "SUCCESS: Job ID %d submitted successfully.",
                     job->id);

            printf("\nJob submitted: %d - %s\n",
                   job->id, job->filename);
        }
    }

    else if (strcmp(request, "VIEW") == 0) {
        strcpy(response, "PRINT QUEUE:\n");

        for (int i = 0; i < job_count; i++) {
            char line[200];

            snprintf(line, sizeof(line),
                     "Job ID: %d | File: %s | Status: %s\n",
                     jobs[i].id,
                     jobs[i].filename,
                     jobs[i].status);

            if (strlen(response) + strlen(line)
                < sizeof(response) - 1) {
                strcat(response, line);
            }
        }

        if (job_count == 0)
            strcat(response, "No print jobs available.\n");
    }

    else if (strncmp(request, "STATUS:", 7) == 0) {
        int id = atoi(request + 7);
        int found = 0;

        for (int i = 0; i < job_count; i++) {
            if (jobs[i].id == id) {
                snprintf(response, sizeof(response),
                         "Job ID: %d | File: %s | Status: %s",
                         jobs[i].id,
                         jobs[i].filename,
                         jobs[i].status);
                found = 1;
                break;
            }
        }

        if (!found)
            strcpy(response, "ERROR: Job ID not found.");
    }

    else if (strncmp(request, "CANCEL:", 7) == 0) {
        int id = atoi(request + 7);
        int found = 0;

        for (int i = 0; i < job_count; i++) {
            if (jobs[i].id == id) {
                found = 1;

                if (strcmp(jobs[i].status, "Pending") == 0) {
                    strcpy(jobs[i].status, "Cancelled");
                    save_jobs();

                    strcpy(response,
                           "SUCCESS: Print job cancelled.");
                }
                else {
                    strcpy(response,
                           "ERROR: Only pending jobs can be cancelled.");
                }

                break;
            }
        }

        if (!found)
            strcpy(response, "ERROR: Job ID not found.");
    }

    else {
        strcpy(response, "ERROR: Invalid request.");
    }

    LeaveCriticalSection(&queue_lock);

    send(client, response, (int)strlen(response), 0);
    shutdown(client, SD_SEND);
    closesocket(client);

    return 0;
}

int main() {
    WSADATA wsa;
    SOCKET server_socket, client_socket;
    struct sockaddr_in server_address;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Winsock initialization failed.\n");
        return 1;
    }

    InitializeCriticalSection(&queue_lock);

    load_jobs();

    printf("Loaded %d saved print jobs.\n", job_count);

    server_socket = socket(AF_INET, SOCK_STREAM, 0);

    if (server_socket == INVALID_SOCKET) {
        printf("Socket creation failed.\n");
        DeleteCriticalSection(&queue_lock);
        WSACleanup();
        return 1;
    }

    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = INADDR_ANY;
    server_address.sin_port = htons(PORT);

    if (bind(server_socket,
             (struct sockaddr*)&server_address,
             sizeof(server_address)) == SOCKET_ERROR) {

        printf("Binding failed. Port may already be in use.\n");
        closesocket(server_socket);
        DeleteCriticalSection(&queue_lock);
        WSACleanup();
        return 1;
    }

    if (listen(server_socket, 10) == SOCKET_ERROR) {
        printf("Listen failed.\n");
        closesocket(server_socket);
        DeleteCriticalSection(&queue_lock);
        WSACleanup();
        return 1;
    }

    HANDLE printer = CreateThread(
        NULL, 0, printer_worker, NULL, 0, NULL
    );

    if (printer == NULL) {
        printf("Printer thread creation failed.\n");
        closesocket(server_socket);
        DeleteCriticalSection(&queue_lock);
        WSACleanup();
        return 1;
    }

    CloseHandle(printer);

    printf("\n====================================\n");
    printf("       PRINTQUEUE SERVER\n");
    printf("====================================\n");
    printf("Server started on port %d\n", PORT);
    printf("Automatic FIFO printer is active.\n");
    printf("Persistent storage is enabled.\n");
    printf("Waiting for client requests...\n");

    while (1) {
        client_socket = accept(server_socket, NULL, NULL);

        if (client_socket == INVALID_SOCKET)
            continue;

        HANDLE thread = CreateThread(
            NULL, 0, handle_client,
            (LPVOID)(uintptr_t)client_socket,
            0, NULL
        );

        if (thread == NULL)
            closesocket(client_socket);
        else
            CloseHandle(thread);
    }

    return 0;
}
