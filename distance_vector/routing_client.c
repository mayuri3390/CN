
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9016

int main()
{
    int sock;
    int choice;
    char buffer[8192];

    struct sockaddr_in server;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0) {
        perror("Socket failed");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0) {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("===== NETWORK ROUTING =====\n");
    printf("1. Shortest Path Routing (Dijkstra)\n");
    printf("2. RIP (Bellman-Ford / Distance Vector)\n");
    printf("3. OSPF (Dijkstra)\n");

    printf("Enter your choice: ");
    scanf("%d", &choice);

    send(sock, &choice, sizeof(choice), 0);

    int n = recv(sock, buffer, sizeof(buffer) - 1, 0);

    if (n > 0) {
        buffer[n] = '\0';
        printf("\n===== SERVER RESULT =====\n");
        printf("%s\n", buffer);
    } else {
        printf("No result received from server.\n");
    }

    close(sock);

    return 0;
}
