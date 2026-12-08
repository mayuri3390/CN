
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9007

int main(void)
{
    int sockfd, packets, ws;
    double Tt, Tp;

    struct sockaddr_in addr;

    char input[256];
    char output[4096];

    int n;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sockfd < 0) {
        perror("Socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1",
                  &addr.sin_addr) <= 0) {
        printf("Invalid server address.\n");
        close(sockfd);
        return 1;
    }

    printf("========== SLIDING WINDOW ARRAY RECEIVER ==========\n");

    printf("Enter transmission time Tt (ms): ");

    if (scanf("%lf", &Tt) != 1)
        return 1;

    printf("Enter propagation time Tp (ms): ");

    if (scanf("%lf", &Tp) != 1)
        return 1;

    printf("Enter number of packets: ");

    if (scanf("%d", &packets) != 1)
        return 1;

    printf("Enter window size Ws: ");

    if (scanf("%d", &ws) != 1)
        return 1;

    if (Tt <= 0 || Tp < 0 ||
        packets < 1 || packets > 100 ||
        ws < 1 || ws > 100) {

        printf("Invalid input values.\n");
        close(sockfd);
        return 1;
    }

    snprintf(input, sizeof(input),
             "%.6f %.6f %d %d",
             Tt, Tp, packets, ws);

    if (connect(sockfd, (struct sockaddr *)&addr,
                sizeof(addr)) < 0) {

        perror("Connection failed");
        printf("Start sliding_window_server first.\n");

        close(sockfd);
        return 1;
    }

    if (send(sockfd, input, strlen(input), 0) < 0) {
        perror("Send");
        close(sockfd);
        return 1;
    }

    printf("\n========== SERVER OUTPUT ==========\n\n");

    while ((n = recv(sockfd, output,
                     sizeof(output) - 1, 0)) > 0) {

        output[n] = '\0';
        printf("%s", output);
    }

    if (n < 0)
        perror("Receive");

    close(sockfd);

    return 0;
}
