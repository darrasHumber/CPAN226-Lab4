// timedDelayThreads.c
// Mohammed Darras
// n01548460
// Course: CPAN226 - Lab 4


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#define sleep(x) Sleep(1000 * (x))
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#endif

#define PORT 8080

// Holds the info we need to pass into each thread
typedef struct {
    SOCKET socket;
    int id;
} ClientArgs;

// This function runs in its own thread for each client
void* handle_client(void* arg) {
    ClientArgs* ca = (ClientArgs*)arg;
    SOCKET client_socket = ca->socket;
    int client_id = ca->id;
    free(arg); // free the memory we allocated in main

    char* message =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 13\r\n"
        "Connection: close\r\n"
        "\r\n"
        "Hello Client!";

    printf("[Server] Handling client %d...\n", client_id);
    printf("[Server] Sleeping 5 seconds to simulate work...\n");
    sleep(5);

    send(client_socket, message, (int)strlen(message), 0);
    printf("[Server] Done with client %d.\n", client_id);

#ifdef _WIN32
    closesocket(client_socket);
#else
    close(client_socket);
#endif
    return NULL;
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    SOCKET server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int addr_len = sizeof(client_addr);
    int client_count = 0;

    server_socket = socket(AF_INET, SOCK_STREAM, 0);

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_socket, 10);

    printf("Multithreaded server running on port %d...\n", PORT);

    while (1) {
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &addr_len);

        if (client_socket != INVALID_SOCKET) {
            client_count++;

            // Put the client info in a struct and pass it to the thread
            ClientArgs* args = malloc(sizeof(ClientArgs));
            args->socket = client_socket;
            args->id = client_count;

            // Spawn a new thread for this client
            pthread_t tid;
            pthread_create(&tid, NULL, handle_client, args);

            // Detach so memory is freed automatically when thread finishes
            pthread_detach(tid);
        }
    }

#ifdef _WIN32
    closesocket(server_socket);
    WSACleanup();
#else
    close(server_socket);
#endif
    return 0;
}