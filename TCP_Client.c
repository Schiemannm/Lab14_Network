/**********************************************
* Filename: TCP_Client.c
* Description: Lab 14 - TCP banking client.
*              Prompts the user for an account number, an action
*              (withdrawal, deposit, balance, exit) and an amount, sends the
*              request to the server, and prints the server's reply.
*              Based on the TCP Client.c example by Bob Turney.
* Author: Matthew Schiemann
* Date: 12/2/2026
* Note: gcc -o Client TCP_Client.c
* ./Client
* ./Server
***********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
// define some constants
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1"//"192.168.24.27" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234
struct sockaddr_in server_addr;
int sock;

int  client_init(const char *ip);
int  read_full(int fd, char *buf, int size);
int  write_full(int fd, const char *buf, int size);
void prompt(const char *msg, char *buf, int size);
int main(int argc, char *argv[])
{
    char request[MAX], reply[MAX];
    char input[MAX], action[MAX];
    int account;
    double amount;

    // Use the IP from the command line if given, otherwise loopback
    const char *ip = (argc > 1) ? argv[1] : SERVER_IP;

    if (client_init(ip) < 0)
        return 1;

    while (1)   // processing loop
    {
        amount = 0.0;

        // ---- 1. Account number ----
        prompt("Enter account number (or exit): ", input, MAX);
        if (!strcmp(input, "exit"))
        {
            // Allow "exit" right at the first prompt too
            account = 0;
            strcpy(action, "exit");
        }
        else if (sscanf(input, "%d", &account) != 1 || account <= 0)
        {
            printf("Please enter a positive account number.\n");
            continue;
        }
        else
        {
            // ---- 2. Action ----
            prompt("Enter action (withdrawal, deposit, balance, exit): ", action, MAX);
            if (strcmp(action, "withdrawal") && strcmp(action, "deposit") &&
                strcmp(action, "balance") && strcmp(action, "exit"))
            {
                printf("Unknown action '%s'.\n", action);
                continue;
            }

            // ---- 3. Amount (only for deposit and withdrawal) ----
            if (!strcmp(action, "withdrawal") || !strcmp(action, "deposit"))
            {
                prompt("Enter amount: ", input, MAX);
                if (sscanf(input, "%lf", &amount) != 1 || amount <= 0)
                {
                    printf("Please enter a positive amount.\n");
                    continue;
                }
            }
        }

        // ---- 4. Build the request "<account> <action> <amount>" and send it ----
        memset(request, 0, MAX);
        snprintf(request, MAX, "%d %.31s %.2f", account, action, amount);
        if (write_full(sock, request, MAX) < 0)
        {
            perror("client write");
            break;
        }
        printf("client wrote: %s\n", request);

        // ---- 5. Wait for the server's reply ----
        if (read_full(sock, reply, MAX) <= 0)
        {
            printf("server closed the connection\n");
            break;
        }
        reply[MAX - 1] = '\0';
        printf("server replied: %s\n\n", reply);

        if (!strcmp(action, "exit"))
            break;
    }

    close(sock);
    return 0;
}
/*
Create the TCP socket and connect to the server at ip:SERVER_PORT.
Returns 0 on success, -1 on failure.
*/
int client_init(const char *ip)
{
    printf("create stream socket\n");
    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0)
    {
        perror("socket call failed");
        return -1;
    }

    printf("fill server address with host IP and Port number\n");
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) != 1)
    {
        printf("invalid IP address: %s\n", ip);
        return -1;
    }
    server_addr.sin_port = htons(SERVER_PORT);

    printf("connect to server %s:%d\n", ip, SERVER_PORT);
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("connect failed (is ./Server running?)");
        return -1;
    }
    printf("connected ok ...\n");
    printf("client init done\n\n");
    return 0;
}

/*
Print a prompt, read one line from the keyboard, and remove the newline.
*/
void prompt(const char *msg, char *buf, int size)
{
    printf("%s", msg);
    fflush(stdout);                    // show the prompt before waiting
    if (fgets(buf, size, stdin) == NULL)
    {
        printf("\n");
        close(sock);
        exit(0);
    }
    buf[strcspn(buf, "\n")] = '\0';    // remove the \n
}

// Keep reading until all `size` bytes arrive (TCP can split messages). 
int read_full(int fd, char *buf, int size)
{
    int total = 0;
    while (total < size)
    {
        int n = read(fd, buf + total, size - total);
        if (n <= 0)
            return n;
        total += n;
    }
    return total;
}

// Keep writing until all `size` bytes are sent.
int write_full(int fd, const char *buf, int size)
{
    int total = 0;
    while (total < size)
    {
        int n = write(fd, buf + total, size - total);
        if (n <= 0)
            return -1;
        total += n;
    }
    return total;
}