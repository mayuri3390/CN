
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9004

int main()
{
    int sock;
    char buffer[2048];
    struct sockaddr_in server;

    // Create socket
    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("Socket error");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    // Connect to server
    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0) {

        perror("Connection failed. Start server first");
        close(sock);
        return 1;
    }

    printf("\n========== RECEIVED GBN REPORT ==========\n");

    // Receive report
    ssize_t n;

    while ((n = recv(sock, buffer, sizeof(buffer), 0)) > 0) {
        fwrite(buffer, 1, n, stdout);
    }

    printf("\n========== END OF REPORT ==========\n");

    close(sock);

    return 0;
}
