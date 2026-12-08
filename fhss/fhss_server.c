
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdarg.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9001
#define MAX_DATA 100
#define MAX_BITS 800
#define OUT 100000

void add(char *report, int *p, const char *format, ...)
{
    if (*p >= OUT - 1)
        return;

    va_list args;
    va_start(args, format);

    int n = vsnprintf(report + *p, OUT - *p, format, args);

    va_end(args);

    if (n > 0 && n < OUT - *p)
        *p += n;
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
    int n, dataLen = 0;
    int bitCount = 0, p = 0;
    int i, j;

    char received[200] = "";
    char buffer[128];
    char mode;
    char data[MAX_DATA];

    char binary[MAX_BITS + 1] = "";
    char spread[MAX_BITS * 4 + 1] = "";
    char report[OUT] = "";

    char *codes[] = {
        "1000", "0100", "0010", "0001"
    };

    int frequency[] = {
        200, 300, 400, 500,
        600, 700, 800, 900
    };

    struct sockaddr_in serverAddr;

    /* Create socket */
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

    /* Bind */
    if (bind(server_fd, (struct sockaddr *)&serverAddr,
             sizeof(serverAddr)) < 0)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }

    /* Listen */
    if (listen(server_fd, 5) < 0)
    {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("FHSS Server waiting on port %d...\n", PORT);

    /* Accept client */
    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0)
    {
        perror("accept");
        close(server_fd);
        return 1;
    }

    printf("Receiver connected.\n");

    /* Receive input */
    while ((n = recv(client_fd, buffer, sizeof(buffer), 0)) > 0)
    {
        if (dataLen + n >= sizeof(received))
        {
            printf("Input too long.\n");
            close(client_fd);
            close(server_fd);
            return 1;
        }

        memcpy(received + dataLen, buffer, n);
        dataLen += n;
        received[dataLen] = '\0';
    }

    if (n < 0)
    {
        perror("recv");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    /* Validate input format */
    if (dataLen < 3 || received[1] != '\n')
    {
        printf("Invalid input format.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    mode = received[0];
    strcpy(data, received + 2);

    int length = strlen(data);

    if (length == 0)
    {
        printf("Empty input.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    /* Binary input */
    if (mode == 'B')
    {
        for (i = 0; i < length; i++)
        {
            if (data[i] != '0' && data[i] != '1')
            {
                printf("Invalid binary input.\n");
                close(client_fd);
                close(server_fd);
                return 1;
            }

            binary[bitCount++] = data[i];
        }
    }

    /* Text input */
    else if (mode == 'T')
    {
        if (length > 99)
        {
            printf("Text too long.\n");
            close(client_fd);
            close(server_fd);
            return 1;
        }

        for (i = 0; i < length; i++)
        {
            unsigned char ch = (unsigned char)data[i];

            for (j = 7; j >= 0; j--)
            {
                binary[bitCount++] = ((ch >> j) & 1) + '0';
            }
        }
    }
    else
    {
        printf("Invalid mode.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    binary[bitCount] = '\0';

    /* Generate spread data */
    for (i = 0; i < bitCount; i++)
    {
        if (binary[i] == '1')
            strcpy(spread + i * 4, codes[i % 4]);
        else
            strcpy(spread + i * 4, "0000");
    }

    spread[bitCount * 4] = '\0';

    add(report, &p,
        "\nFREQUENCY HOPPING SPREAD SPECTRUM (FHSS)\n"
        "=========================================\n");

    if (mode == 'B')
    {
        /* BINARY OUTPUT */

        add(report, &p,
            "Input Type: BINARY\n"
            "Original Data: %s\n"
            "Spread Data:\n",
            data);

        for (i = 0; i < bitCount; i++)
        {
            add(report, &p, "%.4s ", spread + i * 4);
        }

        /* Binary spreading table with channel and frequency */
        add(report, &p,
            "\n\nSPREADING TABLE\n"
            "---------------------------------------------------------------------\n"
            "Bit No. | Input Bit | Spread Code | Channel | Frequency\n"
            "---------------------------------------------------------------------\n");

        for (i = 0; i < bitCount; i++)
        {
            int index = i % 8;

            add(report, &p,
                "%-7d | %-9c | %-11.4s | F%-7d | %d kHz\n",
                i + 1,
                binary[i],
                spread + i * 4,
                index + 1,
                frequency[index]);
        }

        /* Frequency hopping sequence */
        add(report, &p,
            "\nFREQUENCY HOPPING SEQUENCE\n");

        for (i = 0; i < bitCount; i++)
        {
            add(report, &p, "F%d", (i % 8) + 1);

            if (i < bitCount - 1)
                add(report, &p, " -> ");
        }

        /* Frequency sequence */
        add(report, &p, "\n\nFREQUENCY SEQUENCE:\n");

        for (i = 0; i < 8; i++)
        {
            add(report, &p, "F%d = %d kHz\n",
                i + 1, frequency[i]);
        }
    }
    else
    {
        /* TEXT OUTPUT - UNCHANGED */

        add(report, &p,
            "Input Type: TEXT\n"
            "Original Data: %s\n",
            data);

        /* Character channel table */
        add(report, &p,
            "\nCHARACTER CHANNEL TABLE\n"
            "------------------------------------\n"
            "Data | Channel | Frequency\n"
            "------------------------------------\n");

        for (i = 0; i < length; i++)
        {
            int index = i % 8;

            add(report, &p,
                "%-4c | F%-7d | %d kHz\n",
                data[i], index + 1, frequency[index]);
        }

        /* Frequency hopping sequence */
        add(report, &p,
            "\nFREQUENCY HOPPING SEQUENCE\n");

        for (i = 0; i < length; i++)
        {
            add(report, &p, "F%d", (i % 8) + 1);

            if (i < length - 1)
                add(report, &p, " -> ");
        }

        add(report, &p, "\n\nFREQUENCY SEQUENCE:\n");

        for (i = 0; i < 8; i++)
        {
            add(report, &p, "F%d = %d kHz\n",
                i + 1, frequency[i]);
        }
    }

    printf("\n%s\n", report);

    /* Send report */
    if (send_all(client_fd, report, strlen(report)) < 0)
        perror("send");

    close(client_fd);
    close(server_fd);

    return 0;
}
