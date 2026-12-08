
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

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

int send_and_wait(int sockfd, struct Packet *packet,
                  struct sockaddr_in *server) {
    struct Packet reply;
    socklen_t len = sizeof(*server);

    for (int attempt = 1; attempt <= 5; attempt++) {

        sendto(sockfd, packet, sizeof(*packet), 0,
               (struct sockaddr *)server, sizeof(*server));

        int n = recvfrom(sockfd, &reply, sizeof(reply), 0,
                         (struct sockaddr *)server, &len);

        if (n >= 0 && reply.type == ACK &&
            reply.seq == packet->seq) {
            return 1;
        }

        printf("Timeout. Retrying packet %u...\n", packet->seq);
    }

    return 0;
}

int main() {
    int sockfd;
    struct sockaddr_in server;
    struct Packet packet;
    FILE *fp;
    char filepath[300];
    char *filename;
    unsigned long long filesize = 0;
    unsigned int seq = 0;
    size_t bytes;

    struct timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0) {
        perror("Socket creation failed");
        return 1;
    }

    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO,
               &timeout, sizeof(timeout));

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    printf("Enter file path: ");
    fgets(filepath, sizeof(filepath), stdin);
    filepath[strcspn(filepath, "\n")] = '\0';

    fp = fopen(filepath, "rb");

    if (fp == NULL) {
        perror("File opening failed");
        return 1;
    }

    fseek(fp, 0, SEEK_END);
    filesize = (unsigned long long)ftell(fp);
    rewind(fp);

    filename = strrchr(filepath, '/');
    filename = filename ? filename + 1 : filepath;

    memset(&packet, 0, sizeof(packet));
    packet.type = START;
    packet.file_size = filesize;
    strncpy(packet.filename, filename, sizeof(packet.filename) - 1);

    if (!send_and_wait(sockfd, &packet, &server)) {
        printf("Receiver not responding.\n");
        fclose(fp);
        close(sockfd);
        return 1;
    }

    printf("Sending file: %s\n", filename);

    while ((bytes = fread(packet.data, 1, CHUNK, fp)) > 0) {

        packet.type = DATA;
        packet.seq = seq;
        packet.size = bytes;

        if (!send_and_wait(sockfd, &packet, &server)) {
            printf("Transfer failed at packet %u\n", seq);
            fclose(fp);
            close(sockfd);
            return 1;
        }

        seq++;
    }

    memset(&packet, 0, sizeof(packet));
    packet.type = END;
    packet.seq = 0;

    if (send_and_wait(sockfd, &packet, &server)) {
        printf("File sent successfully!\n");
    } else {
        printf("Receiver did not confirm completion.\n");
    }

    fclose(fp);
    close(sockfd);

    return 0;
}
