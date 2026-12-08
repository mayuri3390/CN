
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9014
#define SIZE 1024
#define NAME_SIZE 100
#define SIZE_SIZE 32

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
    int sockfd;
    struct sockaddr_in server;

    char filepath[300];
    char filename[NAME_SIZE] = {0};
    char size_buffer[SIZE_SIZE] = {0};
    char buffer[SIZE];

    unsigned long long file_size;
    unsigned long long sent = 0;

    printf("====================================\n");
    printf("          TCP FILE SENDER\n");
    printf("====================================\n");

    // Enter file path
    printf("Enter file path: ");
    scanf(" %299s", filepath);

    // Open file in binary mode
    FILE *fp = fopen(filepath, "rb");

    if (fp == NULL)
    {
        printf("File not found!\n");
        return 1;
    }

    // Find file size
    fseek(fp, 0, SEEK_END);
    file_size = (unsigned long long)ftell(fp);
    rewind(fp);

    // Extract filename
    char *base = strrchr(filepath, '/');

    if (base != NULL)
        base++;
    else
        base = filepath;

    if (strlen(base) >= NAME_SIZE)
    {
        printf("Filename is too long!\n");
        fclose(fp);
        return 1;
    }

    strcpy(filename, base);

    // Create TCP socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sockfd < 0)
    {
        printf("Socket creation failed\n");
        fclose(fp);
        return 1;
    }

    // Server address
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    if (connect(sockfd, (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        perror("Connection failed");
        close(sockfd);
        fclose(fp);
        return 1;
    }

    printf("\nConnected to server!\n");

    // Prepare file size
    snprintf(size_buffer, sizeof(size_buffer),
             "%llu", file_size);

    // Send filename
    if (send_all(sockfd, filename, NAME_SIZE) < 0)
    {
        printf("Filename sending failed\n");
        close(sockfd);
        fclose(fp);
        return 1;
    }

    // Send file size
    if (send_all(sockfd, size_buffer, SIZE_SIZE) < 0)
    {
        printf("File size sending failed\n");
        close(sockfd);
        fclose(fp);
        return 1;
    }

    printf("Sending file: %s\n", filename);

    // Send file data
    while (1)
    {
        int n = fread(buffer, 1, SIZE, fp);

        if (n == 0)
            break;

        if (send_all(sockfd, buffer, n) < 0)
        {
            printf("File sending failed\n");
            break;
        }

        sent += n;
    }

    if (sent == file_size)
        printf("File sent successfully!\n");
    else
        printf("File transfer incomplete!\n");

    printf("Total bytes sent: %llu\n", sent);

    fclose(fp);
    close(sockfd);

    return 0;
}
