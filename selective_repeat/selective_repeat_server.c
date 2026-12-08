#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9005
#define MAXP 300
#define OUT 24000

void add(char *output, int *p, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    int n = vsnprintf(output + *p, OUT - *p, format, args);

    va_end(args);

    if (n > 0 && n < OUT - *p)
        *p += n;
}

int main()
{
    int server, client, opt = 1;
    int packets, Ws, interval;
    int lost[MAXP + 1] = {0};

    int totalTx = 0;
    int retransmissions = 0;
    int p = 0;

    double Tt, Tp;
    double timer;
    double totalSenderTime = 0;
    double totalReceiverTime = 0;

    char input[200];
    char output[OUT] = "";

    struct sockaddr_in addr, cl;
    socklen_t len = sizeof(cl);

    /* Create TCP socket */
    server = socket(AF_INET, SOCK_STREAM, 0);

    if (server < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    /* Bind */
    if (bind(server, (struct sockaddr *)&addr,
             sizeof(addr)) < 0)
    {
        perror("Bind failed");
        close(server);
        return 1;
    }

    /* Listen */
    if (listen(server, 1) < 0)
    {
        perror("Listen failed");
        close(server);
        return 1;
    }

    printf("Selective Repeat Server Waiting...\n");

    /* Accept client */
    client = accept(server, (struct sockaddr *)&cl, &len);

    if (client < 0)
    {
        perror("Accept failed");
        close(server);
        return 1;
    }

    printf("Receiver connected. Waiting for inputs...\n");

    /* Receive inputs from receiver/client */
    int n = recv(client, input, sizeof(input) - 1, 0);

    if (n <= 0)
    {
        printf("Input not received!\n");
        close(client);
        close(server);
        return 1;
    }

    input[n] = '\0';

    if (sscanf(input, "%lf %lf %d %d %d",
               &Tt, &Tp, &packets, &Ws, &interval) != 5)
    {
        printf("Invalid input format!\n");
        close(client);
        close(server);
        return 1;
    }

    /* Validate inputs */
    if (Tt <= 0 || Tp < 0 ||
        packets < 1 || packets > MAXP ||
        Ws < 1 || Ws > packets || interval < 1)
    {
        printf("Invalid input values!\n");
        close(client);
        close(server);
        return 1;
    }

    printf("Inputs received successfully!\n");

    /* Calculate timer */
    timer = Tt + (2 * Tp);

    /* Mark initially lost packets */
    for (int i = interval; i <= packets; i += interval)
        lost[i] = 1;

    add(output, &p,
        "SELECTIVE REPEAT ARQ PROTOCOL\n"
        "--------------------------------\n"
        "Transmission Time (Tt) = %.2lf\n"
        "Propagation Time (Tp) = %.2lf\n"
        "Total packets = %d\n"
        "Window size = %d\n"
        "Every %d-th packet is initially lost.\n"
        "Timer for each packet = Tt + 2Tp = %.2lf\n"
        "Rule: Retransmit only the lost packet.\n\n",
        Tt, Tp, packets, Ws, interval, timer);

    /* Process each window */
    for (int base = 1; base <= packets; base += Ws)
    {
        int end = base + Ws - 1;

        if (end > packets)
            end = packets;

        int count = end - base + 1;
        int lostCount = 0;

        add(output, &p,
            "================================\n"
            "WINDOW [%d - %d]\n"
            "================================\n",
            base, end);

        /* Sender window */
        add(output, &p, "\nSENDER WINDOW:\n");

        for (int i = base; i <= end; i++)
        {
            totalTx++;

            add(output, &p,
                "Packet %d sent | Timer = %.2lf | ",
                i, timer);

            if (lost[i])
            {
                lostCount++;

                add(output, &p,
                    "TIMEOUT - No ACK received\n");
            }
            else
            {
                add(output, &p,
                    "ACK received before timeout\n");
            }
        }

        /* Receiver window */
        add(output, &p, "\nRECEIVER WINDOW:\n");

        for (int i = base; i <= end; i++)
        {
            if (lost[i])
            {
                add(output, &p,
                    "Packet %d: NOT RECEIVED\n", i);
            }
            else
            {
                add(output, &p,
                    "Packet %d: RECEIVED, ACK sent\n", i);
            }
        }

        /* Retransmit only lost packets */
        add(output, &p, "\nSELECTIVE RETRANSMISSION:\n");

        for (int i = base; i <= end; i++)
        {
            if (lost[i])
            {
                totalTx++;
                retransmissions++;

                add(output, &p,
                    "Retransmit packet %d: RECEIVED, ACK sent\n",
                    i);
            }
        }

        /* Calculate window times */
        double senderTime =
            (count * Tt) + (2 * Tp) +
            (lostCount * timer);

        double receiverTime =
            (count * Tt) + Tp +
            (lostCount * (Tt + Tp));

        totalSenderTime += senderTime;
        totalReceiverTime += receiverTime;

        add(output, &p,
            "\nSENDER WINDOW TOTAL TIME = %.2lf\n"
            "RECEIVER WINDOW TOTAL TIME = %.2lf\n"
            "Lost packets in this window = %d\n"
            "Retransmissions in this window = %d\n\n",
            senderTime, receiverTime,
            lostCount, lostCount);
    }

    /* Final report */
    add(output, &p,
        "================================\n"
        "FINAL REPORT\n"
        "================================\n"
        "Original transmissions = %d\n"
        "Retransmissions = %d\n"
        "Total transmissions = %d\n"
        "Total sender time = %.2lf\n"
        "Total receiver time = %.2lf\n",
        packets, retransmissions, totalTx,
        totalSenderTime, totalReceiverTime);

    printf("\nSimulation completed.\n");

    /* Send report to receiver */
    int sent = 0;
    int outputLength = strlen(output);

    while (sent < outputLength)
    {
        int bytes = send(client, output + sent,
                         outputLength - sent, 0);

        if (bytes <= 0)
            break;

        sent += bytes;
    }

    close(client);
    close(server);

    return 0;
}