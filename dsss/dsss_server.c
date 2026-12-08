#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9002
#define MAX_BITS 16

void xor_operation(char a[], char b[], char result[])
{
    int i;

    for (i = 0; i < 11; i++)
    {
        result[i] = (a[i] == b[i]) ? '0' : '1';
    }

    result[11] = '\0';
}

int send_all(int sock, char *data, int length)
{
    int sent = 0;

    while (sent < length)
    {
        int n = send(sock, data + sent, length - sent, 0);

        if (n <= 0)
            return -1;

        sent += n;
    }

    return 0;
}

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in serverAddr;

    char barker[] = "10110111000";
    char data[MAX_BITS + 1] = "";
    char expanded[12];
    char spreadBlock[12];
    char senderBus[MAX_BITS * 11 + 1] = "";
    char finalBus[MAX_BITS * 11 + 1] = "";
    char finalOutput[MAX_BITS + 1] = "";

    char report[12000] = "";
    char row[300];

    int i, j, n;
    int dataLen = 0;

    char buffer[128];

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
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server_fd, (struct sockaddr *)&serverAddr,
             sizeof(serverAddr)) < 0)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0)
    {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("DSSS Server waiting on port %d...\n", PORT);

    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0)
    {
        perror("accept");
        close(server_fd);
        return 1;
    }

    printf("Sender connected.\n");

    /* Receive input */
    while ((n = recv(client_fd, buffer, sizeof(buffer), 0)) > 0)
    {
        if (dataLen + n > MAX_BITS)
        {
            char error[] = "Error: Enter maximum 16 binary bits.\n";
            send_all(client_fd, error, strlen(error));
            close(client_fd);
            close(server_fd);
            return 0;
        }

        memcpy(data + dataLen, buffer, n);
        dataLen += n;
        data[dataLen] = '\0';
    }

    if (n < 0)
    {
        perror("recv");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    if (dataLen == 0)
    {
        char error[] = "Error: Input cannot be empty.\n";
        send_all(client_fd, error, strlen(error));
        close(client_fd);
        close(server_fd);
        return 0;
    }

    /* Validate binary input */
    for (i = 0; i < dataLen; i++)
    {
        if (data[i] != '0' && data[i] != '1')
        {
            char error[] = "Error: Enter binary digits 0 and 1 only.\n";
            send_all(client_fd, error, strlen(error));
            close(client_fd);
            close(server_fd);
            return 0;
        }
    }

    /* Header */
    snprintf(report, sizeof(report),
             "========== DSSS - DIRECT SEQUENCE SPREAD SPECTRUM ==========\n\n"
             "N = %s  (11-bit Barker Code)\n"
             "B = %s\n\n"
             "SENDING SIDE\n"
             "------------------------------------------------------------\n"
             "XOR TABLE\n"
             "0 XOR 0 = 0\n"
             "0 XOR 1 = 1\n"
             "1 XOR 0 = 1\n"
             "1 XOR 1 = 0\n\n"
             "SPREADING: Each input bit is expanded to 11 bits.\n"
             "Then XOR is performed with the Barker code.\n\n"
             "Barker Code: %s\n\n"
             "Bit No. | Input Bit | Expanded Data | XOR Output\n"
             "------------------------------------------------------------\n",
             barker, data, barker);

    /* First XOR: Spread each input bit */
    for (i = 0; i < dataLen; i++)
    {
        for (j = 0; j < 11; j++)
            expanded[j] = data[i];

        expanded[11] = '\0';

        xor_operation(barker, expanded, spreadBlock);

        snprintf(row, sizeof(row),
                 "%-7d | %-9c | %-13s | %s\n",
                 i + 1, data[i], expanded, spreadBlock);

        strncat(report, row,
                sizeof(report) - strlen(report) - 1);

        strcat(senderBus, spreadBlock);
    }

    /* Show sender bus */
    strncat(report,
            "\nSENDER BUS (Combined Spread Data)\n"
            "------------------------------------------------------------\n",
            sizeof(report) - strlen(report) - 1);

    strncat(report, senderBus,
            sizeof(report) - strlen(report) - 1);

    strncat(report, "\n",
            sizeof(report) - strlen(report) - 1);

    /* Second XOR: XOR every 11-bit block with Barker code */
    strncat(report,
            "\nXOR SENDER BUS AGAIN WITH BARKER CODE\n"
            "------------------------------------------------------------\n"
            "Block No. | Sender Bus Block | Barker Code | XOR Output\n"
            "------------------------------------------------------------\n",
            sizeof(report) - strlen(report) - 1);

    for (i = 0; i < dataLen; i++)
    {
        char block[12];
        char xorResult[12];

        for (j = 0; j < 11; j++)
            block[j] = senderBus[i * 11 + j];

        block[11] = '\0';

        xor_operation(block, barker, xorResult);

        snprintf(row, sizeof(row),
                 "%-9d | %-16s | %-11s | %s\n",
                 i + 1, block, barker, xorResult);

        strncat(report, row,
                sizeof(report) - strlen(report) - 1);

        strcat(finalBus, xorResult);

        if (strcmp(xorResult, "11111111111") == 0)
            finalOutput[i] = '1';
        else if (strcmp(xorResult, "00000000000") == 0)
            finalOutput[i] = '0';
        else
            finalOutput[i] = '?';
    }

    finalOutput[dataLen] = '\0';

    /* Show combined 33-bit or longer output */
    strncat(report,
            "\nCOMBINED XOR OUTPUT\n"
            "------------------------------------------------------------\n",
            sizeof(report) - strlen(report) - 1);

    strncat(report, finalBus,
            sizeof(report) - strlen(report) - 1);

    strncat(report, "\n",
            sizeof(report) - strlen(report) - 1);

    /* Divide combined output into 11-bit blocks */
    strncat(report,
            "\nDIVIDING COMBINED OUTPUT INTO 11-BIT BLOCKS\n"
            "------------------------------------------------------------\n",
            sizeof(report) - strlen(report) - 1);

    for (i = 0; i < dataLen; i++)
    {
        char block[12];

        for (j = 0; j < 11; j++)
            block[j] = finalBus[i * 11 + j];

        block[11] = '\0';

        snprintf(row, sizeof(row),
                 "Block %d: %s\n", i + 1, block);

        strncat(report, row,
                sizeof(report) - strlen(report) - 1);
    }

    /* Final recovered data */
    strncat(report,
            "\n========================================\n"
            "FINAL OUTPUT:\n",
            sizeof(report) - strlen(report) - 1);

    strncat(report, finalOutput,
            sizeof(report) - strlen(report) - 1);

    strncat(report,
            "\n========================================\n",
            sizeof(report) - strlen(report) - 1);

    printf("\n%s", report);

    send_all(client_fd, report, strlen(report));

    close(client_fd);
    close(server_fd);

    return 0;
}