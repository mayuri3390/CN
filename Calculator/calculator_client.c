#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int client_socket;
    struct sockaddr_in server_addr;
    int a, b, result;
    char op;

    // Create socket
    client_socket = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9000);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Connect to server
    connect(client_socket, (struct sockaddr *)&server_addr,
            sizeof(server_addr));

    // Enter numbers and operator
    printf("Enter first number: ");
    scanf("%d", &a);

    printf("Enter second number: ");
    scanf("%d", &b);

    printf("Enter operator (+, -, *, /): ");
    scanf(" %c", &op);

    // Send data to server
    send(client_socket, &a, sizeof(a), 0);
    send(client_socket, &b, sizeof(b), 0);
    send(client_socket, &op, sizeof(op), 0);

    // Receive result
    recv(client_socket, &result, sizeof(result), 0);

    printf("Result = %d\n", result);

    close(client_socket);

    return 0;
}