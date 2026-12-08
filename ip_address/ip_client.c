
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9011

int main()
{
    int client_fd;
    struct sockaddr_in serverAddr;

    char ip[100];
    char result[1000];

    client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd < 0)
    {
        perror("Socket");
        return 1;
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(client_fd, (struct sockaddr *)&serverAddr,
                sizeof(serverAddr)) < 0)
    {
        perror("Connect");
        close(client_fd);
        return 1;
    }

    printf("\n===== IP ADDRESS CLASS AND TYPE =====\n");

    printf("Enter IPv4 Address: ");
    scanf("%99s", ip);

    send(client_fd, ip, strlen(ip), 0);

    int n = recv(client_fd, result, sizeof(result) - 1, 0);

    if (n > 0)
    {
        result[n] = '\0';
        printf("\n========== SERVER RESPONSE ==========\n");
        printf("%s\n", result);
    }
    else
    {
        printf("No response from server.\n");
    }

    close(client_fd);

    return 0;
}
