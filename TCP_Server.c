/**********************************************
* Filename: TCP_Server.c
* Description: Lab 14 - TCP banking server.
*              Waits for a client, receives requests of the form
*              "<account> <action> <amount>", keeps a running balance for
*              each account, writes every transaction to a log file, and
*              sends the result back to the client.
*              Based on the TCP Server.c example by Bob Turney.
* Author: Matthew Schiemann
* Date: 12/2/2026
* Note: gcc -o Server TCP_Server.c
* ./Client
* ./Server
***********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

// define some constants
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "192.168.193.167" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234
#define MAX_ACCOUNTS 100
#define LOG_FILE "transactions.log"
// One bank account
typedef struct {
    int number;
    double balance;
} account_t;

account_t accounts[MAX_ACCOUNTS];   // all accounts the server knows about
int num_accounts = 0;               // how many are in use
struct sockaddr_in server_addr, client_addr;
int mysock, csock, r, len, n;
int server_init(void);
int read_full(int fd, char *buf, int size);
int write_full(int fd, const char *buf, int size);
account_t *find_account(int number);
void handle_request(const char *request, char *reply, int *done);
void log_transaction(int number, const char *action, double amount,
                     double balance, const char *result);
int main(void)
{
    char line[MAX], reply[MAX];
    socklen_t len;
    int done = 0;           

    if (server_init() < 0)
        return 1;

    while (!done)            // accept one client at a time
    {
        printf("server: accepting new connection ...\n");
        len = sizeof(client_addr);
        csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
        if (csock < 0)
        {
            perror("server accept error");
            continue;        // try again instead of using a bad socket
        }
        printf("server accepted a client connection from\n");
        printf("Client: IP=%s port=%d\n", inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));

        while (1)            // handle requests from this client
        {
            // Read one full request
            if (read_full(csock, line, MAX) <= 0)
            {
                printf("server: client disconnected, waiting for another\n");
                break;
            }
            line[MAX - 1] = '\0';          // make sure it's a valid string
            printf("server read: %s\n", line);

            // transaction and build reply
            handle_request(line, reply, &done);

            // Send reply back
            if (write_full(csock, reply, MAX) < 0)
            {
                perror("server write");
                break;
            }
            printf("server wrote: %s\n", reply);

            if (done)                      // client sent "exit"
                break;
        }
        close(csock);                      // done with this client
    }

    printf("server: exit received, shutting down\n");
    close(mysock);
    return 0;
}
int server_init()
{
printf("create stream socket\n");
mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
if (mysock < 0)
{
perror("socket call failed");
return -1;
}
// Let the server reuse the port right away after it stops
int opt = 1;
setsockopt(mysock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

printf("fill server address with host IP and Port number\n");
memset(&server_addr, 0, sizeof(server_addr));
server_addr.sin_family = AF_INET;
//inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
server_addr.sin_port = htons(SERVER_PORT);
printf("bind the socket\n");
r = bind(mysock, (struct sockaddr*)&server_addr, sizeof(server_addr));
if (r<0)
{
perror("bind failed");
return -1;
}
printf("server is listening ...\n");
if (listen(mysock, 5) < 0)   // queue length of 5
{
    perror("listen failed");
    return -1;
}
printf("server init done\n");
return 0;
}

/*
Like we talked about in class about not recieving everything we send potentially, 
we need to make sure we read everything we expect.  
This function will keep reading until we have all the bytes we expect.
TCP is a byte stream, so one read() may return less than we asked for.
Keep reading until we have all `size` bytes.
Returns size on success, 0 if the client closed the connection, -1 on error.
*/
int read_full(int fd, char *buf, int size)
{
    int total = 0;
    while (total < size)
    {
        int n = read(fd, buf + total, size - total);
        if (n <= 0)
            return n;        // 0 = client closed, -1 = error
        total += n;
    }
    return total;
}

/* Same idea for sending: keep writing until all `size` bytes are sent. */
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
/*
Find an account by its number.
First time means account created
Returns a pointer to the account, or NULL if the table is full.
*/
account_t *find_account(int number)
{
    // Look through the accounts we already have
    for (int i = 0; i < num_accounts; i++)
    {
        if (accounts[i].number == number)
            return &accounts[i];
    }

    // Not found: make a new one if there's room
    if (num_accounts == MAX_ACCOUNTS)
        return NULL;
    accounts[num_accounts].number = number;
    accounts[num_accounts].balance = 0.0;
    return &accounts[num_accounts++];
}

/*
Process one request "<account> <action> <amount>" and write the reply.
Sets *done to 1 when the client sends "exit".
*/
void handle_request(const char *request, char *reply, int *done)
{
    int number;
    char action[32];
    double amount = 0.0;

    memset(reply, 0, MAX);   // start with an empty, zero-filled reply

    // Split the request into its 3 parts
    int fields = sscanf(request, "%d %31s %lf", &number, action, &amount);
    if (fields < 2)
    {
        snprintf(reply, MAX, "ERROR: bad request");
        return;
    }

    // exit 
    if (strcmp(action, "exit") == 0)
    {
        log_transaction(number, "exit", 0.0, 0.0, "session ended");
        snprintf(reply, MAX, "Goodbye");
        *done = 1;
        return;
    }

    account_t *acct = find_account(number);
    if (acct == NULL)
    {
        snprintf(reply, MAX, "ERROR: too many accounts");
        return;
    }

    // deposit
    if (strcmp(action, "deposit") == 0)
    {
        if (amount <= 0)
        {
            snprintf(reply, MAX, "DENIED: deposit must be positive. Balance: $%.2f",
                     acct->balance);
            log_transaction(number, "deposit", amount, acct->balance, "denied");
            return;
        }
        acct->balance += amount;
        snprintf(reply, MAX, "ACCEPTED: deposited $%.2f. Balance: $%.2f",
                 amount, acct->balance);
        log_transaction(number, "deposit", amount, acct->balance, "accepted");
    }
    // withdrawal
    else if (strcmp(action, "withdrawal") == 0)
    {
        if (amount <= 0)
        {
            snprintf(reply, MAX, "DENIED: withdrawal must be positive. Balance: $%.2f",
                     acct->balance);
            log_transaction(number, "withdrawal", amount, acct->balance, "denied");
        }
        else if (amount > acct->balance)
        {
            // Not enough money: refuse and leave the balance alone
            snprintf(reply, MAX, "DENIED: insufficient funds. Balance: $%.2f",
                     acct->balance);
            log_transaction(number, "withdrawal", amount, acct->balance,
                            "denied - insufficient funds");
        }
        else
        {
            acct->balance -= amount;
            snprintf(reply, MAX, "ACCEPTED: withdrew $%.2f. Balance: $%.2f",
                     amount, acct->balance);
            log_transaction(number, "withdrawal", amount, acct->balance, "accepted");
        }
    }
    // balance 
    else if (strcmp(action, "balance") == 0)
    {
        snprintf(reply, MAX, "ACCEPTED: balance is $%.2f", acct->balance);
        log_transaction(number, "balance", 0.0, acct->balance, "accepted");
    }
    // anything else 
    else
    {
        snprintf(reply, MAX, "ERROR: unknown action '%s'", action);
    }
}

/*
Add one line to the transaction log:
date/time | account | action | amount | ending balance | result
*/
void log_transaction(int number, const char *action, double amount, double balance, const char *result)
{
    FILE *fp = fopen(LOG_FILE, "a");   
    if (fp == NULL)
    {
        perror("open log");
        return;
    }

    // Build a timestamp like "2026-12-02 19:20:39"
    char stamp[32];
    time_t now = time(NULL);
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    fprintf(fp, "%s | Account %d | %-10s | Amount $%10.2f | Balance $%10.2f | %s\n", stamp, number, action, amount, balance, result);

    fclose(fp);   // close right away so the line is saved even if the server is killed
}