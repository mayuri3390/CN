
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9017
#define N 6
#define INF 999

char nodes[N] = {'a', 'b', 'c', 'd', 'e', 'z'};

int graph[N][N] = {
    {0,   4,   2, INF, INF, INF},
    {4,   0,   1,   5, INF, INF},
    {2,   1,   0,   8,  10, INF},
    {INF, 5,   8,   0,   2,   6},
    {INF,INF, 10,   2,   0,   3},
    {INF,INF,INF,   6,   3,   0}
};

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    int dist[N], visited[N] = {0}, next[N];
    char result[2048] = "";
    char temp[200];

    // Create TCP socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("Socket failed");
        return 1;
    }

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    // Bind
    if (bind(server_fd, (struct sockaddr *)&server,
             sizeof(server)) < 0) {
        perror("Bind failed");
        return 1;
    }

    // Listen
    listen(server_fd, 5);

    printf("OSPF Server waiting for client...\n");

    // Accept client
    client_fd = accept(server_fd,
                       (struct sockaddr *)&client, &len);

    if (client_fd < 0) {
        perror("Accept failed");
        return 1;
    }

    printf("Client connected.\n");

    // Initialize distances from destination z
    for (int i = 0; i < N; i++) {
        dist[i] = INF;
        next[i] = -1;
    }

    dist[5] = 0;

    // Dijkstra's algorithm
    for (int count = 0; count < N; count++) {

        int u = -1, min = INF;

        // Find minimum distance node
        for (int i = 0; i < N; i++) {
            if (!visited[i] && dist[i] < min) {
                min = dist[i];
                u = i;
            }
        }

        if (u == -1)
            break;

        visited[u] = 1;

        // Update neighbouring nodes
        for (int v = 0; v < N; v++) {

            if (graph[u][v] != INF &&
                graph[u][v] != 0 &&
                !visited[v] &&
                dist[u] + graph[u][v] < dist[v]) {

                dist[v] = dist[u] + graph[u][v];
                next[v] = u;
            }
        }
    }

    // Prepare result
    strcat(result, "OSPF - DIJKSTRA'S ALGORITHM\n");
    strcat(result, "\nRouting Table (Destination: z)\n");
    strcat(result, "Node\tDistance\tNext Hop\n");

    for (int i = 0; i < N; i++) {
        if (i == 5) {
            sprintf(temp, "%c\t%d\t\t-\n", nodes[i], dist[i]);
        } else {
            sprintf(temp, "%c\t%d\t\t%c\n",
                    nodes[i], dist[i],
                    next[i] == -1 ? '-' : nodes[next[i]]);
        }

        strcat(result, temp);
    }

    // Prepare shortest path from a to z
    strcat(result, "\nShortest Path: ");

    int current = 0;
    int total = 0;

    while (current != 5) {
        sprintf(temp, "%c -> ", nodes[current]);
        strcat(result, temp);

        if (next[current] == -1)
            break;

        total += graph[current][next[current]];
        current = next[current];
    }

    sprintf(temp, "z\nTotal Cost: %d\n", total);
    strcat(result, temp);

    // Send result to client
    send(client_fd, result, strlen(result) + 1, 0);

    printf("Shortest path calculated and sent.\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
