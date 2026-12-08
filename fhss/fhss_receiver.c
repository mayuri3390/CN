
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9001

int main()
{
    int sock, n;
    char mode;
    char data[100];
    char input[110];
    char output[1024];

    struct sockaddr_in server;

    /* Create socket */
    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("socket");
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

    printf("Connected to FHSS Server!\n");

    /* Select input type */
    printf("\nSelect input type:\n");
    printf("T - Text\n");
    printf("B - Binary\n");
    printf("Enter choice: ");

    scanf(" %c", &mode);

    if (mode >= 'a' && mode <= 'z')
        mode -= 32;

    if (mode != 'T' && mode != 'B')
    {
        printf("Invalid choice!\n");
        close(sock);
        return 1;
    }

    /* Take input */
    printf("Enter your data: ");
    scanf("%99s", data);

    int length = strlen(data);

    if (length == 0)
    {
        printf("Empty input!\n");
        close(sock);
        return 1;
    }

    /* Validate binary input */
    if (mode == 'B')
    {
        for (int i = 0; i < length; i++)
        {
            if (data[i] != '0' && data[i] != '1')
            {
                printf("Enter only 0 and 1 for binary input.\n");
                close(sock);
                return 1;
            }
        }
    }

    /* Prepare input */
    snprintf(input, sizeof(input), "%c\n%s", mode, data);

    /* Send input */
    if (send(sock, input, strlen(input), 0) < 0)
    {
        perror("send");
        close(sock);
        return 1;
    }

    shutdown(sock, SHUT_WR);

    printf("\nData sent successfully!\n");
    printf("\n========== FHSS SERVER REPORT ==========\n");

    /* Receive report */
    while ((n = recv(sock, output, sizeof(output), 0)) > 0)
    {
        fwrite(output, 1, n, stdout);
    }

    close(sock);

    return 0;
}
