#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9005

int main()
{
    int sock, n;

    double Tt, Tp;
    int packets, Ws, interval;

    char input[200];
    char output[1024];

    struct sockaddr_in server;

    /* Create TCP socket */
    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    /* Connect to server */
    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        perror("Connection failed. Start server first");
        close(sock);
        return 1;
    }

    printf("Connected to Selective Repeat Server!\n\n");

    /* Take inputs from receiver/client */
    printf("Enter Transmission Time (Tt): ");
    scanf("%lf", &Tt);

    printf("Enter Propagation Time (Tp): ");
    scanf("%lf", &Tp);

    printf("Enter total packets: ");
    scanf("%d", &packets);

    printf("Enter window size: ");
    scanf("%d", &Ws);

    printf("Enter loss interval: ");
    scanf("%d", &interval);

    if (Tt <= 0 || Tp < 0 ||
        packets < 1 || packets > 300 ||
        Ws < 1 || Ws > packets || interval < 1)
    {
        printf("Invalid input values!\n");
        close(sock);
        return 1;
    }

    /* Send inputs to server */
    snprintf(input, sizeof(input),
             "%.2lf %.2lf %d %d %d",
             Tt, Tp, packets, Ws, interval);

    if (send(sock, input, strlen(input), 0) < 0)
    {
        perror("Sending inputs failed");
        close(sock);
        return 1;
    }

    printf("\nInputs sent to server successfully!\n");
    printf("\n========== SERVER REPORT ==========\n\n");

    /* Receive server report */
    while ((n = recv(sock, output, sizeof(output), 0)) > 0)
    {
        fwrite(output, 1, n, stdout);
    }

    close(sock);

    return 0;
}