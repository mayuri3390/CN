#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

int main()
{
    int client_fd;
    struct sockaddr_in serverAddr;

    char data[17];
    char report[2048];
    int n;

    client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd < 0)
    {
        perror("socket");
        return 1;
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(9002);
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(client_fd, (struct sockaddr *)&serverAddr,
                sizeof(serverAddr)) < 0)
    {
        perror("connect");
        close(client_fd);
        return 1;
    }

    printf("Enter binary data (maximum 16 bits): ");

    if (scanf("%16s", data) != 1)
    {
        close(client_fd);
        return 1;
    }

    if (send(client_fd, data, strlen(data), 0) < 0)
    {
        perror("send");
        close(client_fd);
        return 1;
    }

    shutdown(client_fd, SHUT_WR);

    printf("\n========== DSSS SERVER OUTPUT ==========\n\n");

    while ((n = recv(client_fd, report,
                     sizeof(report) - 1, 0)) > 0)
    {
        report[n] = '\0';
        printf("%s", report);
    }

    if (n < 0)
        perror("recv");

    close(client_fd);

    return 0;
}