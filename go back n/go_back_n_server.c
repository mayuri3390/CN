
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9004
#define MAXP 100
#define OUT 30000

void add(char *out, int *used, const char *fmt, ...)
{
    if (*used >= OUT - 1)
        return;

    va_list ap;
    va_start(ap, fmt);

    int n = vsnprintf(out + *used, OUT - *used, fmt, ap);

    va_end(ap);

    if (n > 0) {
        if (n >= OUT - *used)
            *used = OUT - 1;
        else
            *used += n;
    }
}

int main()
{
    int server, client, opt = 1;
    int totalPackets, windowSize, interval;
    int totalTx = 0, retransmissions = 0;
    int lost[MAXP + 1] = {0};

    double Tt, Tp, timer;
    double totalTime = 0;

    char report[OUT] = {0};
    int used = 0;

    struct sockaddr_in addr, cl;
    socklen_t len = sizeof(cl);

    // Create TCP socket
    server = socket(AF_INET, SOCK_STREAM, 0);

    if (server < 0) {
        perror("Socket error");
        return 1;
    }

    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    // Bind and listen
    if (bind(server, (struct sockaddr *)&addr,
             sizeof(addr)) < 0 || listen(server, 1) < 0) {
        perror("Server error");
        close(server);
        return 1;
    }

    printf("========== GO-BACK-N SERVER ==========\n");
    printf("Waiting for receiver connection...\n");

    // Accept receiver
    client = accept(server, (struct sockaddr *)&cl, &len);

    if (client < 0) {
        perror("Accept error");
        close(server);
        return 1;
    }

    // Read inputs
    printf("Enter transmission time Tt: ");
    scanf("%lf", &Tt);

    printf("Enter propagation time Tp: ");
    scanf("%lf", &Tp);

    printf("Enter total number of packets: ");
    scanf("%d", &totalPackets);

    printf("Enter window size: ");
    scanf("%d", &windowSize);

    printf("Enter loss interval (e.g. 3): ");
    scanf("%d", &interval);

    if (Tt <= 0 || Tp < 0 ||
        totalPackets < 1 || totalPackets > MAXP ||
        windowSize < 1 || windowSize > totalPackets ||
        interval < 1) {

        printf("Invalid input.\n");
        close(client);
        close(server);
        return 1;
    }

    // Mark packets lost on first transmission
    for (int i = interval; i <= totalPackets; i += interval)
        lost[i] = 1;

    timer = Tt + 2 * Tp;

    add(report, &used,
        "========== GO-BACK-N ARQ ==========\n"
        "Tt = %.2f\nTp = %.2f\n"
        "Timer = Tt + 2Tp = %.2f\n"
        "Total packets = %d\n"
        "Window size = %d\n"
        "Every %d-th packet is initially lost.\n\n",
        Tt, Tp, timer, totalPackets, windowSize, interval);

    int base = 1;
    int windowNo = 1;

    while (base <= totalPackets) {

        int end = base + windowSize - 1;
        int firstLost = 0;
        int count;

        if (end > totalPackets)
            end = totalPackets;

        count = end - base + 1;

        add(report, &used,
            "----- WINDOW %d [%d to %d] -----\n",
            windowNo++, base, end);

        // Original transmissions
        for (int i = base; i <= end; i++) {

            totalTx++;

            add(report, &used,
                "Transmit packet %d | Timer = %.2f\n",
                i, timer);

            if (lost[i]) {

                add(report, &used,
                    "Packet %d -> LOST, no ACK\n", i);

                if (firstLost == 0)
                    firstLost = i;
            }
            else if (firstLost != 0) {

                add(report, &used,
                    "Packet %d -> OUT OF ORDER, discarded\n", i);
            }
            else {

                add(report, &used,
                    "Packet %d -> RECEIVED, ACK %d\n", i, i);
            }
        }

        // First transmission time for this window
        double windowTime = count * Tt + 2 * Tp;

        add(report, &used,
            "\nSender window time = %d x %.2f + 2 x %.2f"
            " = %.2f\n",
            count, Tt, Tp, windowTime);

        add(report, &used,
            "Receiver window time = %d x %.2f"
            " = %.2f\n",
            count, Tt, count * Tt);

        if (firstLost != 0) {

            int retransmitCount = end - firstLost + 1;

            add(report, &used,
                "\nTimeout! Go-Back-N retransmits "
                "packets %d to %d:\n",
                firstLost, end);

            // Retransmit lost and following packets
            for (int i = firstLost; i <= end; i++) {

                totalTx++;
                retransmissions++;

                add(report, &used,
                    "Retransmit packet %d -> RECEIVED, ACK %d\n",
                    i, i);
            }

            double retransmitTime =
                retransmitCount * Tt + 2 * Tp;

            add(report, &used,
                "Retransmission time = %d x %.2f + 2 x %.2f"
                " = %.2f\n",
                retransmitCount, Tt, Tp, retransmitTime);

            windowTime += retransmitTime;
        }

        totalTime += windowTime;

        add(report, &used,
            "Total time for this sender window = %.2f\n",
            windowTime);

        add(report, &used,
            "-----------------------------------\n\n");

        base = end + 1;
    }

    add(report, &used,
        "========== FINAL RESULT ==========\n"
        "Original transmissions = %d\n"
        "Retransmissions = %d\n"
        "Total transmissions = %d\n"
        "Total communication time = %.2f\n"
        "==================================\n",
        totalPackets, retransmissions, totalTx, totalTime);

    // Display report on server
    printf("\n%s", report);

    // Send complete report to receiver
    int sent = 0;

    while (sent < used) {

        int n = send(client, report + sent, used - sent, 0);

        if (n <= 0)
            break;

        sent += n;
    }

    close(client);
    close(server);

    return 0;
}
