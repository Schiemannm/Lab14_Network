# Lab 14 — Networking Banking Application

Matthew Schiemann
Jonathan Cortes · CPE2600 Section 121

The interactive C client sends banking requests over TCP to a local server at
172.20.10.6. The server keeps separate balances for accounts 1 through
20 and uses integer cents for all transactions.

## Build and run

Run `make` in Linux or WSL. We started with `./Server` in one terminal and `./Client `172.20.10.6 in
another. The client prompts for an action, then the account and amount when
applicable. Use `exit` to stop both programs. If the client reaches end of input
or disconnects, the server waits for another client.

```text
Action (deposit/withdrawal/balance/exit): deposit
Account number: 101
Amount: 125.50
Accepted. Account 101 balance: $125.50
Action (deposit/withdrawal/balance/exit): withdrawal
Account number: 101
Amount: 150
Rejected: insufficient funds. Account 101 balance: $125.50
Action (deposit/withdrawal/balance/exit): exit
Server and client exiting.
```

The server starts each run with zero balances and writes a new
`transactions.txt` in its working directory. Each valid banking request logs
the timestamp, account, action, amount, ending balance, and result. Rejected
withdrawals are included. To preserve a submission log during a later demo, continue to run the server while the client Ctrl+C and re-enters for persistent information.

We uploaded `transcript.pdf` and `transactions.log` to Canvas along with the
GitHub repository link. Demonstrate a deposit, a withdrawal, a balance query,
and shutdown during the lab demo.
