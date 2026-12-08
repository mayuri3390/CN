
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdarg.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9012
#define REPORT_SIZE 300000
#define MAX_SUBNETS 1024

uint32_t ip_to_num(const char *ip)
{
    struct in_addr addr;

    if (inet_pton(AF_INET, ip, &addr) != 1)
        return 0;

    return ntohl(addr.s_addr);
}

void num_to_ip(uint32_t num, char *ip)
{
    struct in_addr addr;

    addr.s_addr = htonl(num);
    inet_ntop(AF_INET, &addr, ip, INET_ADDRSTRLEN);
}

uint32_t make_mask(int prefix)
{
    if (prefix == 0)
        return 0;

    return 0xFFFFFFFFu << (32 - prefix);
}

void binary_mask(uint32_t mask, char *out)
{
    int k = 0;

    for (int i = 31; i >= 0; i--)
    {
        out[k++] = (mask & (1u << i)) ? '1' : '0';

        if (i % 8 == 0 && i != 0)
            out[k++] = '.';
    }

    out[k] = '\0';
}

void add(char *report, int *used, const char *format, ...)
{
    if (*used >= REPORT_SIZE - 1)
        return;

    va_list args;
    va_start(args, format);

    int written = vsnprintf(report + *used,
                            REPORT_SIZE - *used,
                            format, args);

    va_end(args);

    if (written > 0)
    {
        if (written >= REPORT_SIZE - *used)
            *used = REPORT_SIZE - 1;
        else
            *used += written;
    }
}

int receive_all(int fd, char *buffer, int size)
{
    int total = 0;

    while (total < size - 1)
    {
        int n = recv(fd, buffer + total, size - 1 - total, 0);

        if (n <= 0)
            break;

        total += n;
    }

    buffer[total] = '\0';
    return total;
}

int send_all(int fd, const char *buffer, int size)
{
    int total = 0;

    while (total < size)
    {
        int n = send(fd, buffer + total, size - total, 0);

        if (n <= 0)
            return 0;

        total += n;
    }

    return 1;
}

int main(void)
{
    int server_fd, client_fd;
    int opt = 1;

    struct sockaddr_in server_addr;

    char input[256] = {0};
    char report[REPORT_SIZE] = {0};

    char ip[INET_ADDRSTRLEN];
    char original_ip[INET_ADDRSTRLEN];
    char network_ip[INET_ADDRSTRLEN];
    char broadcast_ip[INET_ADDRSTRLEN];
    char first_ip[INET_ADDRSTRLEN];
    char last_ip[INET_ADDRSTRLEN];
    char mask_ip[INET_ADDRSTRLEN];
    char binary[40];

    int prefix, subnet_count;
    int borrowed = 0, new_prefix;
    int used = 0;

    uint32_t address, original_mask, network;
    uint32_t subnet_mask;

    uint64_t total_addresses, block_size;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
    {
        perror("Socket creation failed");
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("Bind failed");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0)
    {
        perror("Listen failed");
        close(server_fd);
        return 1;
    }

    printf("FIXED LENGTH SUBNETTING SERVER\n");
    printf("Listening on port %d...\n", PORT);
    printf("Waiting for client...\n");

    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd < 0)
    {
        perror("Accept failed");
        close(server_fd);
        return 1;
    }

    printf("Client connected successfully!\n");

    int received = receive_all(client_fd, input, sizeof(input));

    if (received <= 0)
    {
        printf("Failed to receive input.\n");
        close(client_fd);
        close(server_fd);
        return 1;
    }

    if (sscanf(input, "%15s %d %d",
               ip, &prefix, &subnet_count) != 3 ||
        prefix < 0 || prefix > 30 ||
        subnet_count < 1 || subnet_count > MAX_SUBNETS)
    {
        const char *msg = "Invalid input values.\n";
        send_all(client_fd, msg, strlen(msg));
        close(client_fd);
        close(server_fd);
        return 1;
    }

    struct in_addr test_addr;

    if (inet_pton(AF_INET, ip, &test_addr) != 1)
    {
        const char *msg = "Invalid IPv4 address.\n";
        send_all(client_fd, msg, strlen(msg));
        close(client_fd);
        close(server_fd);
        return 1;
    }

    address = ip_to_num(ip);
    strcpy(original_ip, ip);

    // STEP 1: Calculate borrowed bits

    int power = 1;

    while (power < subnet_count)
    {
        power *= 2;
        borrowed++;
    }

    new_prefix = prefix + borrowed;

    if (new_prefix > 30)
    {
        const char *msg =
            "Too many subnets for this prefix. "
            "At least 2 host bits must remain.\n";

        send_all(client_fd, msg, strlen(msg));
        close(client_fd);
        close(server_fd);
        return 1;
    }

    // STEP 2: Calculate original and new network

    original_mask = make_mask(prefix);
    network = address & original_mask;

    subnet_mask = make_mask(new_prefix);

    total_addresses = 1ULL << (32 - new_prefix);
    block_size = total_addresses;

    num_to_ip(network, network_ip);
    num_to_ip(subnet_mask, mask_ip);
    binary_mask(subnet_mask, binary);

    // STEP 3: Display calculation report

    add(report, &used,
        "\n========== FIXED LENGTH SUBNETTING REPORT ==========\n");

    add(report, &used,
        "Input IP Address       : %s/%d\n",
        original_ip, prefix);

    add(report, &used,
        "Original Network ID    : %s\n\n",
        network_ip);

    add(report, &used,
        "STEP 1: CALCULATE BORROWED BITS\n");

    add(report, &used,
        "Formula: 2^b >= Number of Subnets\n");

    add(report, &used,
        "Required subnets = %d\n", subnet_count);

    add(report, &used,
        "2^%d = %d possible subnets\n",
        borrowed, power);

    add(report, &used,
        "Borrowed bits = %d\n\n", borrowed);

    add(report, &used,
        "STEP 2: CALCULATE NEW PREFIX\n");

    add(report, &used,
        "New prefix = Original prefix + Borrowed bits\n");

    add(report, &used,
        "           = %d + %d = /%d\n\n",
        prefix, borrowed, new_prefix);

    add(report, &used,
        "STEP 3: CALCULATE SUBNET MASK\n");

    add(report, &used,
        "Binary subnet mask  : %s\n",
        binary);

    add(report, &used,
        "Decimal subnet mask : %s\n\n",
        mask_ip);

    add(report, &used,
        "STEP 4: CALCULATE ADDRESSES PER SUBNET\n");

    add(report, &used,
        "Host bits = 32 - %d = %d\n",
        new_prefix, 32 - new_prefix);

    add(report, &used,
        "Total addresses = 2^%d = %" PRIu64 "\n",
        32 - new_prefix, total_addresses);

    add(report, &used,
        "Usable hosts = Total addresses - 2\n");

    add(report, &used,
        "             = %" PRIu64 " - 2 = %" PRIu64 "\n\n",
        total_addresses, total_addresses - 2);

    // STEP 5: Display all subnets

    add(report, &used,
        "========== SUBNET DETAILS ==========\n\n");

    for (int i = 0; i < subnet_count; i++)
    {
        uint32_t subnet_network =
            network + (uint32_t)((uint64_t)i * block_size);

        uint32_t subnet_broadcast =
            subnet_network + (uint32_t)(block_size - 1);

        num_to_ip(subnet_network, network_ip);
        num_to_ip(subnet_broadcast, broadcast_ip);

        num_to_ip(subnet_network + 1, first_ip);
        num_to_ip(subnet_broadcast - 1, last_ip);

        add(report, &used,
            "SUBNET S%d\n", i + 1);

        add(report, &used,
            "Subnet ID / Network ID : %s/%d\n",
            network_ip, new_prefix);

        add(report, &used,
            "Subnet Mask            : %s\n",
            mask_ip);

        add(report, &used,
            "Broadcast ID           : %s\n",
            broadcast_ip);

        add(report, &used,
            "Usable IP Range         : %s - %s\n",
            first_ip, last_ip);

        add(report, &used,
            "Total addresses         : %" PRIu64 "\n",
            total_addresses);

        add(report, &used,
            "Usable hosts            : %" PRIu64 "\n\n",
            total_addresses - 2);
    }

    printf("\n%s", report);

    if (send_all(client_fd, report, used))
        printf("\nReport sent to client successfully.\n");
    else
        perror("Send failed");

    close(client_fd);
    close(server_fd);

    return 0;
}
