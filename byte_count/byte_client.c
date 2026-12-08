
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9020

int send_all(int sock, void *buffer, int length)
{
    int total = 0;
    int n;

    while (total < length)
    {
        n = send(sock, (char *)buffer + total,
                 length - total, 0);

        if (n <= 0)
            return 0;

        total += n;
    }

    return 1;
}

int recv_all(int sock, void *buffer, int length)
{
    int total = 0;
    int n;

    while (total < length)
    {
        n = recv(sock, (char *)buffer + total,
                 length - total, 0);

        if (n <= 0)
            return 0;

        total += n;
    }

    return 1;
}

int main()
{
    int sock;
    struct sockaddr_in server_addr;

    char data[255];
    char ack[100];

    unsigned char byte_count;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1",
              &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0)
    {
        perror("Connection failed");
        close(sock);
        return 1;
    }

    printf("Connected to Byte Count Server!\n");

    printf("Enter data: ");
    fgets(data, sizeof(data), stdin);

    // Remove newline
    data[strcspn(data, "\n")] = '\0';

    int data_length = strlen(data);

    if (data_length == 0 || data_length > 254)
    {
        printf("Enter between 1 and 254 characters.\n");
        close(sock);
        return 1;
    }

    // Teacher's formula: Byte Count = Data Length + 1
    byte_count = data_length + 1;

    printf("\nActual Data Length = %d\n", data_length);
    printf("Byte Count = %d + 1 = %u\n",
           data_length, byte_count);

    // Send byte count first
    if (!send_all(sock, &byte_count, 1))
    {
        printf("Error sending byte count.\n");
        close(sock);
        return 1;
    }

    // Send data
    if (!send_all(sock, data, data_length))
    {
        printf("Error sending data.\n");
        close(sock);
        return 1;
    }

    printf("Frame sent successfully!\n");

    // Receive acknowledgement
    int i = 0;
    char ch;

    while (i < 99)
    {
        if (!recv_all(sock, &ch, 1))
            break;

        if (ch == '\0')
            break;

        ack[i++] = ch;
    }

    ack[i] = '\0';

    printf("Server Response: %s\n", ack);

    close(sock);

    return 0;
}
