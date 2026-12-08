
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9007
#define REPORT_SIZE 20000

struct Input
{
    int n;
    double tt;
    double tp;
};

int send_all(int fd, const void *buffer, size_t size)
{
    size_t total = 0;

    while (total < size)
    {
        int bytes = send(fd, (const char *)buffer + total,
                         size - total, 0);

        if (bytes <= 0)
            return 0;

        total += bytes;
    }

    return 1;
}

int main()
{
    int client_fd;
    struct sockaddr_in serverAddr;
    struct Input input;

    char report[REPORT_SIZE + 1];
    int n;

    client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd < 0)
    {
        perror("socket");
        return 1;
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(client_fd, (struct sockaddr *)&serverAddr,
                sizeof(serverAddr)) < 0)
    {
        perror("connect");
        close(client_fd);
        return 1;
    }

    printf("\n===== 1-BIT SLIDING WINDOW PROTOCOL =====\n");

    printf("Enter number of packets (1-100): ");
    scanf("%d", &input.n);

    printf("Enter Transmission Time (Tt): ");
    scanf("%lf", &input.tt);

    printf("Enter Propagation Time (Tp): ");
    scanf("%lf", &input.tp);

    if (input.n < 1 || input.n > 100 ||
        input.tt <= 0 || input.tp < 0)
    {
        printf("Invalid input.\n");
        close(client_fd);
        return 1;
    }

    if (!send_all(client_fd, &input, sizeof(input)))
    {
        perror("send");
        close(client_fd);
        return 1;
    }

    shutdown(client_fd, SHUT_WR);

    printf("\n========== SERVER OUTPUT ==========\n");

    while ((n = recv(client_fd, report, REPORT_SIZE, 0)) > 0)
    {
        report[n] = '\0';
        printf("%s", report);
    }

    if (n < 0)
        perror("recv");

    close(client_fd);

    return 0;
}
