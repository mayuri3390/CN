
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server;
    char buffer[1024] = {0};

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(9005);

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));
    listen(server_fd, 5);

    printf("Server waiting for client...\n");

    client_fd = accept(server_fd, NULL, NULL);
    recv(client_fd, buffer, sizeof(buffer) - 1, 0);

    printf("Client says: %s\n", buffer);

    send(client_fd, "Hello Client", strlen("Hello Client"), 0);

    close(client_fd);
    close(server_fd);
    return 0;
}
