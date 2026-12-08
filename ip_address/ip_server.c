
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9011

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in serverAddr;

    char ip[100];
    char result[1000];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr *)&serverAddr,
             sizeof(serverAddr)) < 0)
    {
        perror("Bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 1) < 0)
    {
        perror("Listen");
        close(server_fd);
        return 1;
    }

    printf("IP Class Server Waiting...\n");

    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0)
    {
        perror("Accept");
        close(server_fd);
        return 1;
    }

    int bytes = recv(client_fd, ip, sizeof(ip) - 1, 0);

    if (bytes <= 0)
    {
        printf("IP address not received.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    ip[bytes] = '\0';

    struct in_addr addr;

    if (inet_pton(AF_INET, ip, &addr) != 1)
    {
        snprintf(result, sizeof(result),
                 "Invalid IPv4 address: %s", ip);
    }
    else
    {
        unsigned int first;

        first = ntohl(addr.s_addr) >> 24;

        char ipClass[30];
        char ipType[100];

        if (first >= 1 && first <= 126)
            strcpy(ipClass, "Class A");
        else if (first == 127)
            strcpy(ipClass, "Class A (Loopback range)");
        else if (first >= 128 && first <= 191)
            strcpy(ipClass, "Class B");
        else if (first >= 192 && first <= 223)
            strcpy(ipClass, "Class C");
        else if (first >= 224 && first <= 239)
            strcpy(ipClass, "Class D");
        else
            strcpy(ipClass, "Class E");

        if (first == 127)
            strcpy(ipType, "Loopback Address");
        else if (first == 10 ||
                 (first == 172 &&
                  ((ntohl(addr.s_addr) >> 16) & 255) >= 16 &&
                  ((ntohl(addr.s_addr) >> 16) & 255) <= 31) ||
                 (first == 192 &&
                  ((ntohl(addr.s_addr) >> 16) & 255) == 168))
            strcpy(ipType, "Private IP Address");
        else if (first == 0)
            strcpy(ipType, "Reserved Address");
        else if (first >= 224 && first <= 239)
            strcpy(ipType, "Multicast Address");
        else if (first >= 240)
            strcpy(ipType, "Reserved / Experimental Address");
        else if (first == 169 &&
                 ((ntohl(addr.s_addr) >> 16) & 255) == 254)
            strcpy(ipType, "Link-local Address");
        else
            strcpy(ipType, "Public IP Address");

        snprintf(result, sizeof(result),
                 "\n===== IP ADDRESS DETAILS =====\n"
                 "IP Address : %s\n"
                 "Class      : %s\n"
                 "Type       : %s\n",
                 ip, ipClass, ipType);
    }

    printf("\n%s\n", result);

    send(client_fd, result, strlen(result), 0);

    close(client_fd);
    close(server_fd);

    return 0;
}
