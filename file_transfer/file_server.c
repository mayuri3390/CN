
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>

#define PORT 9014
#define SIZE 1024
#define NAME_SIZE 100
#define SIZE_SIZE 32

// Receive all bytes
int receive_all(int sockfd, void *buffer, int length)
{
    int total = 0;
    int n;

    while (total < length)
    {
        n = recv(sockfd, (char *)buffer + total,
                 length - total, 0);

        if (n <= 0)
            return -1;

        total += n;
    }

    return total;
}

// Send all bytes
int send_all(int sockfd, const void *buffer, int length)
{
    int total = 0;
    int n;

    while (total < length)
    {
        n = send(sockfd, (const char *)buffer + total,
                 length - total, 0);

        if (n <= 0)
            return -1;

        total += n;
    }

    return total;
}

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    char filename[NAME_SIZE];
    char size_buffer[SIZE_SIZE];
    char buffer[SIZE];
    char filepath[200];

    unsigned long long file_size;
    unsigned long long received = 0;

    mkdir("received_files", 0777);

    // Create TCP socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        printf("Socket creation failed\n");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    // Server address
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    // Bind
    if (bind(server_fd, (struct sockaddr *)&server,
             sizeof(server)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    // Listen
    listen(server_fd, 5);

    printf("====================================\n");
    printf("       TCP FILE RECEIVER\n");
    printf("====================================\n");
    printf("Server waiting for files...\n");

    while (1)
    {
        // Accept client
        client_fd = accept(server_fd,
                           (struct sockaddr *)&client, &len);

        if (client_fd < 0)
        {
            perror("Accept failed");
            continue;
        }

        printf("\nClient connected!\n");

        memset(filename, 0, sizeof(filename));
        memset(size_buffer, 0, sizeof(size_buffer));

        // Receive file name
        if (receive_all(client_fd, filename, NAME_SIZE) < 0)
        {
            printf("Filename receive failed\n");
            close(client_fd);
            continue;
        }

        filename[NAME_SIZE - 1] = '\0';

        // Receive file size
        if (receive_all(client_fd, size_buffer, SIZE_SIZE) < 0)
        {
            printf("File size receive failed\n");
            close(client_fd);
            continue;
        }

        file_size = strtoull(size_buffer, NULL, 10);

        printf("File Name : %s\n", filename);
        printf("File Size : %llu bytes\n", file_size);

        snprintf(filepath, sizeof(filepath),
                 "received_files/%s", filename);

        FILE *fp = fopen(filepath, "wb");

        if (fp == NULL)
        {
            perror("File creation failed");
            close(client_fd);
            continue;
        }

        received = 0;

        // Receive file data
        while (received < file_size)
        {
            int chunk = SIZE;

            if (file_size - received < SIZE)
                chunk = (int)(file_size - received);

            int n = recv(client_fd, buffer, chunk, 0);

            if (n <= 0)
                break;

            fwrite(buffer, 1, n, fp);
            received += n;
        }

        fclose(fp);

        if (received == file_size)
            printf("File received successfully!\n");
        else
            printf("File transfer incomplete!\n");

        printf("Saved at: %s\n", filepath);

        close(client_fd);
    }

    close(server_fd);
    return 0;
}
