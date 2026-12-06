
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#define PORT 8080
#define BUFFER_SIZE 8192

void send_request(char request[]) {
    WSADATA wsa;
    SOCKET client;
    struct sockaddr_in server_address;
    char response[BUFFER_SIZE] = {0};

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Winsock initialization failed.\n");
        return;
    }

    client = socket(AF_INET, SOCK_STREAM, 0);

    if (client == INVALID_SOCKET) {
        printf("Socket creation failed.\n");
        WSACleanup();
        return;
    }

    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    server_address.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(client,
                (struct sockaddr*)&server_address,
                sizeof(server_address)) == SOCKET_ERROR) {
        printf("Connection failed. Start the server first.\n");
        closesocket(client);
        WSACleanup();
        return;
    }

    send(client, request, (int)strlen(request), 0);
    shutdown(client, SD_SEND);

    int total = 0;
    int received;

    while ((received = recv(client,
                            response + total,
                            BUFFER_SIZE - 1 - total,
                            0)) > 0) {
        total += received;

        if (total >= BUFFER_SIZE - 1)
            break;
    }

    response[total] = '\0';

    printf("\n%s\n", total > 0
           ? response : "No response from server.");

    closesocket(client);
    WSACleanup();
}

int main() {
    int choice;
    char input[200];
    char request[BUFFER_SIZE];

    while (1) {
        printf("\n====================================\n");
        printf("          PRINTQUEUE CLIENT\n");
        printf("====================================\n");
        printf("1. Submit Print Job\n");
        printf("2. View Print Queue\n");
        printf("3. Check Job Status\n");
        printf("4. Cancel Print Job\n");
        printf("5. Exit\n");
        printf("Enter your choice: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
            break;

        choice = atoi(input);

        if (choice == 1) {
            printf("Enter document name: ");

            if (fgets(input, sizeof(input), stdin) == NULL)
                continue;

            input[strcspn(input, "\r\n")] = '\0';

            if (strlen(input) == 0 ||
                strchr(input, '|') != NULL) {
                printf("Enter a valid document name.\n");
                continue;
            }

            snprintf(request, sizeof(request),
                     "SUBMIT:%s", input);

            send_request(request);
        }

        else if (choice == 2) {
            send_request("VIEW");
        }

        else if (choice == 3) {
            printf("Enter Job ID: ");

            if (fgets(input, sizeof(input), stdin) == NULL)
                continue;

            snprintf(request, sizeof(request),
                     "STATUS:%d", atoi(input));

            send_request(request);
        }

        else if (choice == 4) {
            printf("Enter Job ID to cancel: ");

            if (fgets(input, sizeof(input), stdin) == NULL)
                continue;

            snprintf(request, sizeof(request),
                     "CANCEL:%d", atoi(input));

            send_request(request);
        }

        else if (choice == 5) {
            printf("Exiting PrintQueue Client.\n");
            break;
        }

        else {
            printf("Invalid choice. Please try again.\n");
        }
    }

    return 0;
}
