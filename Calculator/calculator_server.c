#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

int main()
{
    int server_socket, client_socket;
    struct sockaddr_in server_addr;
    int a, b, result;
    char op;

    // Create socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(9000);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    bind(server_socket, (struct sockaddr *)&server_addr,
         sizeof(server_addr));

    // Listen for client
    listen(server_socket, 5);

    printf("Server waiting for client...\n");

    // Accept client
    client_socket = accept(server_socket, NULL, NULL);

    // Receive numbers and operator
    recv(client_socket, &a, sizeof(a), 0);
    recv(client_socket, &b, sizeof(b), 0);
    recv(client_socket, &op, sizeof(op), 0);

    printf("Received: %d %c %d\n", a, op, b);

    // Perform calculation
    switch(op)
    {
        case '+':
            result = a + b;
            break;

        case '-':
            result = a - b;
            break;

        case '*':
            result = a * b;
            break;

        case '/':
            if(b != 0)
                result = a / b;
            else
            {
                printf("Division by zero is not allowed\n");
                result = 0;
            }
            break;

        default:
            result = 0;
    }

    // Send result to client
    send(client_socket, &result, sizeof(result), 0);

    printf("Result sent: %d\n", result);

    close(client_socket);
    close(server_socket);

    return 0;
}