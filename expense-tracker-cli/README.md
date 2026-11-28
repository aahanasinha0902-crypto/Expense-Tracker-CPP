# Expense Tracker CLI (C++)

A menu-driven command-line application to record, manage and analyse your daily expenses.
Built in **C++17** as **Task 2 (Simple CLI-Based Application)** of the CodeOrbit Tech Software Development Internship.

**GitHub Repository:** https://github.com/YOUR_USERNAME/codeorbit-task2-expense-tracker-cli

---

## Features

- **Add** an expense with amount, category, description and date
- **View** all expenses in a neat, colour-coded table with a running total
- **Update** any expense (press Enter to keep the old value of a field)
- **Delete** an expense with a confirmation step
- **Search / Filter** by category or by keyword in the description
- **Summary report**: total spent, this month's total, average, highest expense, and a category-wise bar chart
- **Automatic saving** to `expenses.csv` after every change, so data is still there the next time you start the program
- Indian number formatting for amounts (for example `Rs. 1,23,456.78`)

## Technologies Used

| Item | Details |
|------|---------|
| Language | C++17 |
| Compiler | g++ (GCC / MinGW-w64) or any C++17 compiler |
| Build tool | Make (optional) |
| Storage | Plain CSV file (`expenses.csv`) |
| Libraries | C++ Standard Library only (no external dependencies) |
| Version control | Git and GitHub |

## Setup Instructions

### 1. Clone the repository

```bash
git clone https://github.com/YOUR_USERNAME/codeorbit-task2-expense-tracker-cli.git
cd codeorbit-task2-expense-tracker-cli
```

### 2. Compile

Using g++ directly (works on Linux, macOS and Windows with MinGW):

```bash
g++ -std=c++17 -Wall -Wextra -o expense_tracker src/main.cpp src/ExpenseManager.cpp src/Validation.cpp
```

Or using Make:

```bash
make
```

### 3. Run

```bash
./expense_tracker          # Linux / macOS
expense_tracker.exe        # Windows (Command Prompt / PowerShell: .\expense_tracker.exe)
```

### Try it with demo data (optional)

Copy the sample file so the program starts with some expenses already loaded:

```bash
cp sample_data/expenses_sample.csv expenses.csv        # Linux / macOS
copy sample_data\expenses_sample.csv expenses.csv      # Windows
```

> Tip: use a modern terminal (Windows Terminal, VS Code terminal, Linux/macOS terminal) to see the colours.

## How to Use

```
  ---------- MAIN MENU ----------
   1. Add expense
   2. View all expenses
   3. Update expense
   4. Delete expense
   5. Search / Filter
   6. Summary report
   7. Exit
  -------------------------------
```

Type the number of the option and press Enter. Every question is checked, and you are asked again if the answer is not valid.

Example of the expense table:

```
  ID    DATE        CATEGORY       DESCRIPTION                           AMOUNT
  -----------------------------------------------------------------------------
  1     2026-11-02  Food           Breakfast at college ca...         Rs. 60.00
  6     2026-11-14  Shopping       Headphones                      Rs. 1,499.00
  -----------------------------------------------------------------------------
  Total (2 records)                                                Rs. 1,559.00
```

## Input Validation

| Input | Rule |
|-------|------|
| Menu choice | Must be a whole number within the menu range |
| Amount | Positive number, at most 2 decimal places, up to 9999999.99 (rejects `-5`, `abc`, `1e3`, `5.`, `0`) |
| Category | Must be chosen from the numbered list |
| Description | Cannot be empty, maximum 60 characters (commas are removed to keep the CSV safe) |
| Date | Strict `YYYY-MM-DD`, real calendar dates only (leap years handled), not in the future |
| ID (update / delete) | Must be a whole number that exists |
| Delete | Needs a `y/n` confirmation |
| Data file | Damaged lines in `expenses.csv` are skipped with a warning instead of crashing the program |

## Project Structure

```
expense-tracker-cli/
├── src/
│   ├── main.cpp              # User interface: menus, prompts, tables (program flow)
│   ├── ExpenseManager.h/.cpp # Data layer: add, update, delete, search, save, load
│   ├── Validation.h/.cpp     # Reusable input checking and formatting helpers
│   ├── Expense.h             # Expense data model (struct)
│   └── Colors.h              # Terminal colour codes
├── sample_data/
│   └── expenses_sample.csv   # Demo data to try the app quickly
├── Makefile
├── .gitignore
└── README.md
```

### Design in short

- **Separation of concerns:** the interface (`main.cpp`), the data logic (`ExpenseManager`) and the input checks (`Validation`) are in separate files.
- **Money is stored in paise** (integer) instead of `double`, so there are no rounding errors.
- **Every change is saved immediately**, so nothing is lost if the program closes unexpectedly.

## Data File Format

`expenses.csv` is created automatically in the folder where you run the program:

```
id,date,category,description,amount
1,2026-11-02,Food,Breakfast at college canteen,60.00
```

## Author

**Yash Kumar**, B.Tech (Electronics and Communication Engineering)
CodeOrbit Tech Software Development Internship, Task 2
