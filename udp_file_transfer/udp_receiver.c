
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>

#define PORT 9015
#define CHUNK 1000

#define START 1
#define DATA  2
#define END   3
#define ACK   4

struct Packet {
    int type;
    unsigned int seq;
    unsigned int size;
    unsigned long long file_size;
    char filename[100];
    char data[CHUNK];
};

int main() {
    int sockfd;
    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);
    struct Packet packet, reply;
    FILE *fp = NULL;
    unsigned int expected = 0;
    unsigned long long received = 0;
    char path[200];

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr *)&server,
             sizeof(server)) < 0) {
        perror("Bind failed");
        return 1;
    }

    mkdir("received_files", 0777);

    printf("UDP Receiver waiting for file...\n");

    while (1) {
        int n = recvfrom(sockfd, &packet, sizeof(packet), 0,
                         (struct sockaddr *)&client, &len);

        if (n < 0)
            continue;

        memset(&reply, 0, sizeof(reply));
        reply.type = ACK;
        reply.seq = packet.seq;

        if (packet.type == START) {
            if (fp != NULL)
                fclose(fp);

            snprintf(path, sizeof(path), "received_files/%s",
                     packet.filename);

            fp = fopen(path, "wb");

            if (fp == NULL) {
                perror("File creation failed");
                continue;
            }

            expected = 0;
            received = 0;

            printf("\nReceiving file: %s\n", packet.filename);
            printf("File size: %llu bytes\n", packet.file_size);

            sendto(sockfd, &reply, sizeof(reply), 0,
                   (struct sockaddr *)&client, len);
        }

        else if (packet.type == DATA && fp != NULL) {

            if (packet.seq == expected) {
                fwrite(packet.data, 1, packet.size, fp);
                received += packet.size;
                expected++;
            }

            if (packet.seq < expected) {
                sendto(sockfd, &reply, sizeof(reply), 0,
                       (struct sockaddr *)&client, len);
            }
        }

        else if (packet.type == END && fp != NULL) {
            fclose(fp);
            fp = NULL;

            sendto(sockfd, &reply, sizeof(reply), 0,
                   (struct sockaddr *)&client, len);

            printf("File received successfully!\n");
            printf("Received: %llu bytes\n", received);
            printf("Saved at: %s\n", path);
        }
    }

    close(sockfd);
    return 0;
}
