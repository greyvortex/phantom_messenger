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

    socket_t sock;
    struct sockaddr_in server;
    char buffer[1024];

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr*)&server, sizeof(server)) < 0) {
        perror("Connection failed");
        return 1;
    }

    const char *message = "Hello from client!";
    send(sock, message, strlen(message), 0);

    int recv_size = recv(sock, buffer, sizeof(buffer) - 1, 0);
    if (recv_size > 0) {
        buffer[recv_size] = '\0';
        printf("Server replied: %s\n", buffer);
    }

    CLOSESOCKET(sock);
    CLEANUP_SOCKETS();

    return 0;
}