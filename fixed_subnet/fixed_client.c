
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9012

int send_all(int fd, const char *buffer, int size)
{
    int total = 0;

    while (total < size)
    {
        int n = send(fd, buffer + total, size - total, 0);

        if (n <= 0)
            return 0;

        total += n;
    }

    return 1;
}

int main(void)
{
    int sockfd;
    struct sockaddr_in server_addr;

    char ip[50];
    char input[256];
    char output[4096];

    int prefix, subnet_count;
    int received;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sockfd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    inet_pton(AF_INET, "127.0.0.1",
              &server_addr.sin_addr);

    printf("===== FIXED LENGTH SUBNETTING CLIENT =====\n");

    printf("Enter network IP (e.g. 198.1.2.0): ");

    if (scanf("%49s", ip) != 1)
    {
        printf("Invalid input.\n");
        close(sockfd);
        return 1;
    }

    printf("Enter original prefix (e.g. 24): ");

    if (scanf("%d", &prefix) != 1)
    {
        printf("Invalid input.\n");
        close(sockfd);
        return 1;
    }

    printf("Enter number of subnets: ");

    if (scanf("%d", &subnet_count) != 1)
    {
        printf("Invalid input.\n");
        close(sockfd);
        return 1;
    }

    if (prefix < 0 || prefix > 30 ||
        subnet_count < 1 || subnet_count > 1024)
    {
        printf("Invalid input values.\n");
        close(sockfd);
        return 1;
    }

    snprintf(input, sizeof(input),
             "%s %d %d", ip, prefix, subnet_count);

    if (connect(sockfd, (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0)
    {
        perror("Connection failed");
        printf("Start fixed_subnet_server first.\n");
        close(sockfd);
        return 1;
    }

    printf("\nConnected to server successfully!\n");
    printf("Sending input to server...\n");

    if (!send_all(sockfd, input, strlen(input)))
    {
        perror("Send failed");
        close(sockfd);
        return 1;
    }

    shutdown(sockfd, SHUT_WR);

    printf("\n===== REPORT RECEIVED FROM SERVER =====\n");

    while ((received = recv(sockfd, output,
                           sizeof(output) - 1, 0)) > 0)
    {
        output[received] = '\0';
        printf("%s", output);
    }

    if (received < 0)
        perror("Receive failed");

    close(sockfd);

    return 0;
}
