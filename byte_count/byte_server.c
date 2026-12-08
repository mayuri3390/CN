
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9020

// Receive exactly the required number of bytes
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

// Send all bytes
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

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server_addr;

    unsigned char byte_count;
    char data[255];
    char ack[] = "ACK: Frame received successfully";

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    listen(server_fd, 5);

    printf("Byte Count Server waiting for client...\n");

    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    printf("Client connected!\n");

    // Receive byte count
    if (!recv_all(client_fd, &byte_count, 1))
    {
        printf("Error receiving byte count.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    printf("\nReceived Byte Count = %u\n", byte_count);

    if (byte_count < 1)
    {
        printf("Invalid byte count!\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    // Teacher's formula: Byte Count - 1
    int data_length = byte_count - 1;

    printf("Data Length = %u - 1 = %d bytes\n",
           byte_count, data_length);

    // Receive actual data
    if (!recv_all(client_fd, data, data_length))
    {
        printf("Error receiving frame data.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    data[data_length] = '\0';

    printf("Received Data = %s\n", data);

    // Send acknowledgement
    send_all(client_fd, ack, strlen(ack));

    close(client_fd);
    close(server_fd);

    return 0;
}
