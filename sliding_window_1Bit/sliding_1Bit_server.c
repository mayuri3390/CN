
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9007
#define MAX 100
#define REPORT_SIZE 20000

struct Input
{
    int n;
    double tt;
    double tp;
};

void add(char *report, int *pos, const char *format, ...)
{
    #include <stdarg.h>
    va_list args;
    va_start(args, format);
    int written = vsnprintf(report + *pos,
                            REPORT_SIZE - *pos,
                            format, args);
    va_end(args);

    if (written > 0 && written < REPORT_SIZE - *pos)
        *pos += written;
}

int receive_all(int fd, void *buffer, size_t size)
{
    size_t total = 0;

    while (total < size)
    {
        int bytes = recv(fd, (char *)buffer + total,
                         size - total, 0);
        if (bytes <= 0)
            return 0;
        total += bytes;
    }
    return 1;
}

void display_array(char *report, int *pos,
                   int T[], int O[], int A[], int n)
{
    add(report, pos, "T (Transmitted)  : ");
    for (int i = 0; i < n; i++)
        add(report, pos, "%d ", T[i]);

    add(report, pos, "\nO (Outstanding)  : ");
    for (int i = 0; i < n; i++)
        add(report, pos, "%d ", O[i]);

    add(report, pos, "\nA (Acknowledged) : ");
    for (int i = 0; i < n; i++)
        add(report, pos, "%d ", A[i]);

    add(report, pos, "\n");
}

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in serverAddr;
    struct Input input;

    char report[REPORT_SIZE] = "";
    int pos = 0;

    int T[MAX] = {0};
    int O[MAX] = {0};
    int A[MAX] = {0};

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("socket");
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
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 1) < 0)
    {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("1-Bit Sliding Window Server Waiting...\n");

    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0)
    {
        perror("accept");
        close(server_fd);
        return 1;
    }

    if (!receive_all(client_fd, &input, sizeof(input)))
    {
        printf("Input receiving failed.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    if (input.n < 1 || input.n > MAX ||
        input.tt <= 0 || input.tp < 0)
    {
        printf("Invalid input.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    double rtt = input.tt + (2 * input.tp);
    double sender_total = 0;
    double receiver_total = 0;

    add(report, &pos,
        "\n========== 1-BIT SLIDING WINDOW ==========\n");

    add(report, &pos, "Number of Packets : %d\n", input.n);
    add(report, &pos, "Tt                : %.2f\n", input.tt);
    add(report, &pos, "Tp                : %.2f\n", input.tp);
    add(report, &pos, "Window Size       : 1\n");
    add(report, &pos, "RTT = Tt + 2Tp    : %.2f\n", rtt);

    for (int i = 0; i < input.n; i++)
    {
        int seq = i % 2;

        double start = i * rtt;
        double receive = start + input.tt + input.tp;
        double ack = start + rtt;

        T[i] = 1;
        O[i] = 1;
        A[i] = 0;

        add(report, &pos,
            "\n\n========================================\n");
        add(report, &pos, "             PACKET %d\n", i + 1);
        add(report, &pos,
            "========================================\n");

        add(report, &pos,
            "Sequence Number : %d\n", seq);

        add(report, &pos,
            "\n------------ SENDER WINDOW ------------\n");

        add(report, &pos,
            "Packet %d transmitted at : %.2f\n",
            i + 1, start);

        add(report, &pos,
            "Timer Started            : %.2f\n", start);

        add(report, &pos,
            "Timer Waiting Until ACK  : %.2f\n", ack);

        add(report, &pos,
            "Timer Duration           : %.2f\n", rtt);

        add(report, &pos,
            "Sender Total Time        : %.2f\n", ack);

        display_array(report, &pos, T, O, A, input.n);

        add(report, &pos,
            "\n----------- RECEIVER WINDOW -----------\n");

        add(report, &pos,
            "Packet %d received at    : %.2f\n",
            i + 1, receive);

        add(report, &pos,
            "ACK %d sent at            : %.2f\n",
            seq, receive);

        add(report, &pos,
            "Receiver Timer            : %.2f\n", receive);

        add(report, &pos,
            "Receiver Total Time       : %.2f\n", receive);

        add(report, &pos,
            "\n------------ ACKNOWLEDGEMENT ------------\n");

        add(report, &pos,
            "ACK %d received by sender at : %.2f\n",
            seq, ack);

        add(report, &pos,
            "Sender Timer Stopped at      : %.2f\n", ack);

        O[i] = 0;
        A[i] = 1;

        add(report, &pos,
            "\n---------- UPDATED SENDER WINDOW ----------\n");

        display_array(report, &pos, T, O, A, input.n);

        add(report, &pos,
            "Sender Total Time : %.2f\n", ack);

        sender_total = ack;
        receiver_total = receive;
    }

    add(report, &pos,
        "\n\n============== FINAL RESULT ==============\n");

    add(report, &pos, "\nFINAL T ARRAY: ");
    for (int i = 0; i < input.n; i++)
        add(report, &pos, "%d ", T[i]);

    add(report, &pos, "\nFINAL O ARRAY: ");
    for (int i = 0; i < input.n; i++)
        add(report, &pos, "%d ", O[i]);

    add(report, &pos, "\nFINAL A ARRAY: ");
    for (int i = 0; i < input.n; i++)
        add(report, &pos, "%d ", A[i]);

    add(report, &pos,
        "\n\nSender Total Time   : %.2f\n", sender_total);

    add(report, &pos,
        "Receiver Total Time : %.2f\n", receiver_total);

    add(report, &pos,
        "Overall Total Time  : %.2f\n", sender_total);

    add(report, &pos,
        "\nAll packets transmitted and acknowledged successfully.\n");

    send(client_fd, report, strlen(report), 0);

    printf("Simulation completed. Report sent to client.\n");

    close(client_fd);
    close(server_fd);

    return 0;
}
