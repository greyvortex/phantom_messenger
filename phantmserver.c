#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef SOCKET socket_t;
    #define CLOSESOCKET closesocket
    #define INIT_SOCKETS() { WSADATA wsa; WSAStartup(MAKEWORD(2,2), &wsa); }
    #define CLEANUP_SOCKETS() WSACleanup()
#else
    #include <unistd.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    typedef int socket_t;
    #define CLOSESOCKET close
    #define INIT_SOCKETS()
    #define CLEANUP_SOCKETS()
#endif

int main() {
    INIT_SOCKETS();

    socket_t server_socket, client_socket;
    struct sockaddr_in server, client;
    char buffer[1024];
    int client_len;

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("Socket creation failed");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(8080);

    if (bind(server_socket, (struct sockaddr*)&server, sizeof(server)) < 0) {
        perror("Bind failed");
        return 1;
    }

    listen(server_socket, 3);
    printf("Server listening on port 8080...\n");

    client_len = sizeof(client);
    client_socket = accept(server_socket, (struct sockaddr*)&client, (socklen_t*)&client_len);
    if (client_socket < 0) {
        perror("Accept failed");
        return 1;
    }

    int recv_size = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    if (recv_size > 0) {
        buffer[recv_size] = '\0';
        printf("Received: %s\n", buffer);
    }

    const char *reply = "Hello from server!";
    send(client_socket, reply, strlen(reply), 0);

    CLOSESOCKET(client_socket);
    CLOSESOCKET(server_socket);
    CLEANUP_SOCKETS();

    return 0;
}