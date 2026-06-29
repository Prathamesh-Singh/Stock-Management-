# 📈 Stock Management System

A terminal-based stock portfolio simulator written in C. Users can sign up, log in, browse stocks by sector, buy/sell shares, and track their portfolio — all from the command line.

---

## Features

- **User Authentication** — Secure sign-up and login with password masking (`getch`) and validation (min 10 chars, 1 uppercase, 1 special character)
- **Dynamic Market Data** — Stock prices and sectors loaded at runtime from a CSV file
- **Live Price Simulation** — Stock prices fluctuate randomly (±5%) each time you view the market
- **Buy Stocks** — Browse stocks by sector and purchase shares using your account balance
- **Sell Stocks** — Sell any holdings at the current simulated market price
- **Portfolio View** — See all your holdings with purchase price, current price, and unrealized P&L
- **Fund Management** — Add funds to your account at any time
- **Persistent Storage** — User profiles and portfolios are saved to binary `.dat` files between sessions

---

## File Structure

```
.
├── StockManagement.c     # Main source file
├── market_data.csv       # Market data (sectors, stocks, prices)
├── users_auth.dat        # Auto-generated: stores user credentials
└── <username>_profile.dat  # Auto-generated per user: stores portfolio & balance
```

---

## Getting Started

### Prerequisites

- A C compiler (GCC recommended)
- Windows (uses `<conio.h>` for password masking)

> **Note:** This project uses `<conio.h>` which is Windows-specific. On Linux/macOS, you'd need to replace `getch()` with a termios-based alternative.

### Compilation

```bash
gcc StockManagement.c -o StockManagement
```

### Running

```bash
./StockManagement
```

---

## Market Data Format

The program reads stock data from `market_data.csv` at startup. The file must be in the same directory as the executable and follow this format:

```
SectorName,StockName,Price
Technology,TechCorp,1500.00
Technology,DataSoft,980.50
Finance,BankPlus,450.00
```

- Up to **20 sectors** supported
- Up to **30 stocks per sector**
- Missing or malformed lines are skipped with a warning

---

## Usage

On launch, you'll see the main menu:

```
=== Welcome to the Stock Management System ===
1. Sign Up
2. Login
3. Exit
```

After logging in, the stock management menu appears:

```
--- Stock Management Menu ---
1. Add Funds
2. Add Stocks (Buy)
3. Sell Stocks
4. View Portfolio
5. Logout
```

### Password Requirements
- Minimum 10 characters
- At least 1 uppercase letter
- At least 1 special character

---

## Limitations

- Passwords are stored in plaintext in `users_auth.dat` — not suitable for production use
- `<conio.h>` dependency makes this Windows-only out of the box
- Portfolio is capped at 50 stock lots per user
- Price simulation is random and resets each session (prices don't persist between runs)

---

## Future Improvements

- [ ] Cross-platform support (replace `conio.h`)
- [ ] Password hashing (e.g. bcrypt or SHA-256)
- [ ] Persistent price history across sessions
- [ ] Transaction history / trade log
- [ ] Stock price graphs (ASCII chart)

---

## License

This project is open source. Feel free to use, modify, and distribute it.