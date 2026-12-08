
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <math.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9007
#define MAX 100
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

void print_array(char *out, int *used, int packets,
                 int base, int next, int ws)
{
    add(out, used, "\nArray: ");

    for (int i = 1; i <= packets; i++) {
        if (i >= base && i < base + ws)
            add(out, used, "[P%-3d]", i);
        else
            add(out, used, " P%-3d ", i);
    }

    add(out, used, "\n        ");

    for (int i = 1; i <= packets; i++) {
        if (i == base)
            add(out, used, " ^BASE ");
        else if (i == next)
            add(out, used, " ^NEXT ");
        else
            add(out, used, "       ");
    }

    add(out, used, "\n");
}

int send_all(int fd, const char *data, int length)
{
    int sent = 0;

    while (sent < length) {
        int n = send(fd, data + sent, length - sent, 0);

        if (n <= 0)
            return -1;

        sent += n;
    }

    return 0;
}

int main(void)
{
    int server_fd, client_fd, opt = 1;
    struct sockaddr_in addr, client;
    socklen_t clen = sizeof(client);

    char input[256] = {0};
    char output[OUT] = {0};

    int used = 0;
    int n;

    double Tt, Tp, a, max_packets;
    int packets, ws, bits = 0, seq_space = 1;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("Socket");
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr,
             sizeof(addr)) < 0) {
        perror("Bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 1) < 0) {
        perror("Listen");
        close(server_fd);
        return 1;
    }

    printf("SLIDING WINDOW ARRAY SERVER\n");
    printf("Waiting for receiver on port %d...\n", PORT);

    client_fd = accept(server_fd,
                       (struct sockaddr *)&client, &clen);

    if (client_fd < 0) {
        perror("Accept");
        close(server_fd);
        return 1;
    }

    n = recv(client_fd, input, sizeof(input) - 1, 0);

    if (n <= 0) {
        printf("Input receive failed.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    input[n] = '\0';

    if (sscanf(input, "%lf %lf %d %d",
               &Tt, &Tp, &packets, &ws) != 4 ||
        Tt <= 0 || Tp < 0 ||
        packets < 1 || packets > MAX ||
        ws < 1 || ws > MAX) {

        const char *msg = "Invalid input.\n";
        send_all(client_fd, msg, strlen(msg));

        close(client_fd);
        close(server_fd);
        return 1;
    }

    a = Tp / Tt;

    max_packets = floor(1 + 2 * a + 1e-9);

    while (seq_space < max_packets + 1) {
        seq_space *= 2;
        bits++;
    }

    if (bits == 0)
        bits = 1;

    seq_space = 1 << bits;

    int max_ws = (int)max_packets;

    if (max_ws > seq_space)
        max_ws = seq_space;

    if (ws > max_ws)
        ws = max_ws;

    add(output, &used,
        "========== SLIDING WINDOW ARRAY DEMONSTRATION ==========\n\n"
        "1. MAXIMUM NUMBER OF PACKETS\n"
        "a = Tp / Tt = %.2f / %.2f = %.2f\n"
        "Maximum packets = 1 + 2a = 1 + 2(%.2f) = %.0f\n\n"
        "2. NUMBER OF BITS IN SEQUENCE NUMBER\n"
        "2^n >= Maximum packets + 1\n"
        "2^n >= %.0f + 1 = %.0f\n",
        Tp, Tt, a, a, 1 + 2 * a,
        max_packets, max_packets + 1);

    int power = 1;

    for (int i = 0; i <= bits; i++) {
        add(output, &used, "2^%d = %d\n", i, power);
        power *= 2;
    }

    add(output, &used,
        "Number of bits = %d\n"
        "Sequence number space = 2^%d = %d\n\n"
        "3. WINDOW SIZE\n"
        "Ws = min(1 + 2a, 2^n)\n"
        "   = min(%.0f, %d)\n"
        "   = %d\n\n"
        "4. SELECTED WINDOW SIZE\n"
        "Window size = %d\n"
        "Number of packets = %d\n",
        bits, bits, seq_space,
        max_packets, seq_space, max_ws,
        ws, packets);

    int base = 1;
    int next = 1;

    add(output, &used,
        "\n5. ARRAY AND WINDOW MOVEMENT\n");

    while (base <= packets) {

        int end = base + ws - 1;

        if (end > packets)
            end = packets;

        add(output, &used,
            "\nWindow starts at P%d and ends at P%d\n",
            base, end);

        print_array(output, &used,
                    packets, base, next, ws);

        while (next <= end) {

            add(output, &used,
                "Sender sends P%d --> Receiver receives P%d\n",
                next, next);

            add(output, &used,
                "Receiver sends ACK%d --> Sender receives ACK%d\n",
                next, next);

            next++;
        }

        base = next;

        add(output, &used,
            "ACK received. Window slides to the next packets.\n");

        if (base <= packets) {
            print_array(output, &used,
                        packets, base, next, ws);
        }
    }

    add(output, &used,
        "\n6. T, O, A TABLE\n\n"
        "Time | T                 | O                 | A\n"
        "-----+-------------------+-------------------+-------------------\n");

    int t = 0;

    for (int i = 1; i <= packets; i++) {

        add(output, &used,
            "t%-3d | P%d transmitted   | P%d outstanding   | -\n",
            t++, i, i);

        add(output, &used,
            "t%-3d | P%d received      | P%d in buffer     | ACK%d sent\n",
            t++, i, i, i);

        add(output, &used,
            "t%-3d | -                 | P%d acknowledged  | ACK%d received\n",
            t++, i, i);
    }

    printf("%s", output);

    if (send_all(client_fd, output, used) < 0)
        perror("Send");

    close(client_fd);
    close(server_fd);

    return 0;
}
