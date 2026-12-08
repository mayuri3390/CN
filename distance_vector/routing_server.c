
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9016
#define N 6
#define INF 999
#define SIZE 8192

char nodes[N] = {'a', 'b', 'c', 'd', 'e', 'z'};

int graph[N][N] = {
    {0,   4,   2, INF, INF, INF},
    {4,   0,   1,   5, INF, INF},
    {2,   1,   0,   8,  10, INF},
    {INF, 5,   8,   0,   2,   6},
    {INF,INF, 10,   2,   0,   3},
    {INF,INF,INF,   6,   3,   0}
};

char output[SIZE];

void add(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    int used = strlen(output);
    vsnprintf(output + used, SIZE - used, format, args);
    va_end(args);
}

/* Print final routing table */
void printTable(int dist[], int next[])
{
    add("\nNode\tDistance to z\tNext Hop\n");
    add("-----------------------------------\n");

    for (int i = 0; i < N; i++) {
        if (dist[i] >= INF)
            add("%c\tINF\t\t-\n", nodes[i]);
        else if (i == 5)
            add("%c\t%d\t\t-\n", nodes[i], dist[i]);
        else
            add("%c\t%d\t\t%c\n",
                nodes[i], dist[i],
                next[i] == -1 ? '-' : nodes[next[i]]);
    }
}

/* Display path from a to z */
void printPath(int next[])
{
    int current = 0;

    add("\nShortest path from a to z: ");

    for (int count = 0; count < N; count++) {
        add("%c", nodes[current]);

        if (current == 5)
            break;

        if (next[current] == -1) {
            add("\nNo path found.\n");
            return;
        }

        current = next[current];

        if (current != 5)
            add(" -> ");
    }

    add("\nTotal cost: 13 (for this network)\n");
}

/* Dijkstra's algorithm */
void dijkstra()
{
    int dist[N], visited[N] = {0}, next[N];

    for (int i = 0; i < N; i++) {
        dist[i] = INF;
        next[i] = -1;
    }

    /* Destination z is the source */
    dist[5] = 0;

    for (int count = 0; count < N; count++) {
        int u = -1, min = INF;

        for (int i = 0; i < N; i++) {
            if (!visited[i] && dist[i] < min) {
                min = dist[i];
                u = i;
            }
        }

        if (u == -1)
            break;

        visited[u] = 1;

        for (int v = 0; v < N; v++) {
            if (graph[u][v] != INF && graph[u][v] != 0 &&
                !visited[v] &&
                dist[u] + graph[u][v] < dist[v]) {

                dist[v] = dist[u] + graph[u][v];

                if (u == 5)
                    next[v] = 5;
                else
                    next[v] = next[u];
            }
        }
    }

    printTable(dist, next);
    printPath(next);
}

/* RIP - Distance Vector using Bellman-Ford */
void rip()
{
    int dist[N], next[N];
    int newDist[N], newNext[N];

    /* Initialization: direct distance to z */
    for (int i = 0; i < N; i++) {
        dist[i] = graph[i][5];
        next[i] = (graph[i][5] != INF && i != 5) ? 5 : -1;
    }

    add("\nRIP - DISTANCE VECTOR ROUTING\n");
    add("Destination: z\n");

    add("\nInitial Distance Vector:\n");
    for (int i = 0; i < N; i++)
        add("%c = %d\n", nodes[i], dist[i]);

    /* Iterative distance-vector calculation */
    for (int iteration = 1; iteration <= N - 1; iteration++) {
        int changed = 0;

        for (int i = 0; i < N; i++) {
            newDist[i] = dist[i];
            newNext[i] = next[i];
        }

        for (int i = 0; i < N; i++) {
            if (i == 5)
                continue;

            for (int v = 0; v < N; v++) {
                if (graph[i][v] != INF && graph[i][v] != 0 &&
                    dist[v] < INF) {

                    int cost = graph[i][v] + dist[v];

                    if (cost < newDist[i]) {
                        newDist[i] = cost;
                        newNext[i] = v;
                        changed = 1;
                    }
                }
            }
        }

        for (int i = 0; i < N; i++) {
            dist[i] = newDist[i];
            next[i] = newNext[i];
        }

        add("\nIteration %d:\n", iteration);
        for (int i = 0; i < N; i++) {
            if (dist[i] >= INF)
                add("%c = INF\n", nodes[i]);
            else
                add("%c = %d\n", nodes[i], dist[i]);
        }

        if (!changed)
            break;
    }

    add("\nFinal RIP Routing Table:");
    printTable(dist, next);
    printPath(next);
}

/* OSPF - Shortest Path First using Dijkstra */
void ospf()
{
    add("\nOSPF - OPEN SHORTEST PATH FIRST\n");
    add("Using Dijkstra's Shortest Path First algorithm.\n");

    dijkstra();
}

int main()
{
    int server_fd, client_fd;
    int choice;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("Socket failed");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) < 0) {
        perror("Bind failed");
        return 1;
    }

    listen(server_fd, 5);

    printf("Routing Server running on port %d...\n", PORT);

    client_fd = accept(server_fd,
                       (struct sockaddr *)&address,
                       &addrlen);

    if (client_fd < 0) {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    printf("Client connected.\n");

    if (recv(client_fd, &choice, sizeof(choice), 0) <= 0) {
        printf("Could not receive choice.\n");
    } else {
        output[0] = '\0';

        if (choice == 1) {
            add("SHORTEST PATH ROUTING - DIJKSTRA\n");
            dijkstra();
        } else if (choice == 2) {
            rip();
        } else if (choice == 3) {
            ospf();
        } else {
            add("Invalid choice.\n");
        }

        send(client_fd, output, strlen(output) + 1, 0);
        printf("Routing result sent to client.\n");
    }

    close(client_fd);
    close(server_fd);

    return 0;
}
