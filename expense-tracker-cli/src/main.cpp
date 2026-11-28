// main.cpp
// Expense Tracker - a menu-driven command-line application in C++.
//
// PROGRAM FLOW
//   1. Start-up: enable colours, load saved expenses from "expenses.csv".
//   2. Main loop: show the menu -> read a choice -> run the matching handler.
//   3. Every change (add / update / delete) is saved to the file immediately,
//      so no data is lost even if the program is closed suddenly.
//   4. Choosing "Exit" ends the loop and the program.
//
// This file only contains the USER INTERFACE (menus, prompts, tables).
// The data and file handling live in ExpenseManager, and the input
// checking lives in Validation.

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "Colors.h"
#include "Expense.h"
#include "ExpenseManager.h"
#include "Validation.h"

using namespace validation;

namespace {

const char* const kDataFile = "expenses.csv";
const size_t kMaxDescriptionLength = 60;

// ===========================================================================
// Small output helpers (coloured messages)
// ===========================================================================

void printSuccess(const std::string& msg) { std::cout << Color::GREEN << "  [OK] " << msg << Color::RESET << "\n"; }
void printError(const std::string& msg)   { std::cout << Color::RED << "  [!] " << msg << Color::RESET << "\n"; }
void printInfo(const std::string& msg)    { std::cout << Color::YELLOW << "  [i] " << msg << Color::RESET << "\n"; }

void printHeading(const std::string& title) {
    std::cout << "\n" << Color::BOLD << Color::CYAN << "=== " << title << " ===" << Color::RESET << "\n";
}

// Cut long text to a fixed width and pad it with spaces so table columns line up.
std::string fit(const std::string& text, size_t width) {
    if (text.size() > width) return text.substr(0, width - 3) + "...";
    return text;
}
std::string padRight(const std::string& text, size_t width) {
    std::string t = fit(text, width);
    return t + std::string(width - t.size(), ' ');
}
std::string padLeft(const std::string& text, size_t width) {
    std::string t = fit(text, width);
    return std::string(width - t.size(), ' ') + t;
}

std::string percentText(double value) {
    std::ostringstream out;
    out.setf(std::ios::fixed);
    out.precision(1);
    out << value << "%";
    return out.str();
}

// ===========================================================================
// Input helpers (every prompt validates the answer and asks again if needed)
// ===========================================================================

// Shows a prompt and reads one line. If the input stream is closed
// (Ctrl+D / Ctrl+Z), the program exits cleanly; data is already saved.
std::string readLine(const std::string& prompt) {
    std::cout << Color::CYAN << prompt << Color::RESET;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\n";
        printInfo("Input closed. Your data is already saved. Goodbye!");
        std::exit(0);
    }
    return line;
}

// Keeps asking until the user types a whole number between low and high.
int readChoice(const std::string& prompt, int low, int high) {
    while (true) {
        int value = 0;
        if (parseInt(readLine(prompt), value) && value >= low && value <= high) return value;
        printError("Invalid choice. Please enter a number from " + std::to_string(low) + " to " +
                   std::to_string(high) + ".");
    }
}

// Yes/No question. Keeps asking until the answer is y/yes/n/no.
bool confirm(const std::string& question) {
    while (true) {
        std::string answer = toLower(trim(readLine(question + " (y/n): ")));
        if (answer == "y" || answer == "yes") return true;
        if (answer == "n" || answer == "no") return false;
        printError("Please type y or n.");
    }
}

// currentPaise > 0 means "we are editing": pressing Enter keeps the old value.
long long promptAmount(long long currentPaise = 0) {
    while (true) {
        std::string prompt = "  Amount in Rs. (e.g. 250 or 99.50)";
        if (currentPaise > 0) prompt += " [" + formatAmount(currentPaise) + "]";
        std::string input = trim(readLine(prompt + ": "));

        if (input.empty() && currentPaise > 0) return currentPaise;

        long long paise = 0;
        if (parseAmount(input, paise)) return paise;
        printError("Invalid amount. Use a positive number with at most 2 decimals (max 9999999.99).");
    }
}

std::string promptCategory(const std::string& current = "") {
    const auto& cats = ExpenseManager::categories();
    std::cout << "  Categories:\n";
    for (size_t i = 0; i < cats.size(); ++i) {
        std::cout << "    " << Color::YELLOW << (i + 1) << Color::RESET << ". " << cats[i] << "\n";
    }
    while (true) {
        std::string prompt = "  Choose category (1-" + std::to_string(cats.size()) + ")";
        if (!current.empty()) prompt += " [" + current + "]";
        std::string input = trim(readLine(prompt + ": "));

        if (input.empty() && !current.empty()) return current;

        int number = 0;
        if (parseInt(input, number) && number >= 1 && number <= static_cast<int>(cats.size())) {
            return cats[number - 1];
        }
        printError("Invalid category. Enter a number from 1 to " + std::to_string(cats.size()) + ".");
    }
}

std::string promptDescription(const std::string& current = "") {
    while (true) {
        std::string prompt = "  Description (short note)";
        if (!current.empty()) prompt += " [" + current + "]";
        std::string input = sanitizeText(readLine(prompt + ": "));

        if (input.empty() && !current.empty()) return current;
        if (input.empty()) {
            printError("Description cannot be empty.");
        } else if (input.size() > kMaxDescriptionLength) {
            printError("Description is too long (max " + std::to_string(kMaxDescriptionLength) + " characters).");
        } else {
            return input;
        }
    }
}

// defaultDate is shown in brackets and used when the user just presses Enter.
std::string promptDate(const std::string& defaultDate) {
    const std::string today = todayDate();
    while (true) {
        std::string input = trim(readLine("  Date YYYY-MM-DD [" + defaultDate + "]: "));
        if (input.empty()) return defaultDate;

        if (!isValidDate(input)) {
            printError("Invalid date. Use the format YYYY-MM-DD (for example 2026-11-26).");
        } else if (input > today) {   // ISO dates compare correctly as text
            printError("Date cannot be in the future (today is " + today + ").");
        } else {
            return input;
        }
    }
}

// Asks for an expense ID. Returns nullptr (after telling the user why) if it cannot continue.
const Expense* promptExistingExpense(const ExpenseManager& manager) {
    std::string input = trim(readLine("  Enter expense ID (press Enter to cancel): "));
    if (input.empty()) {
        printInfo("Cancelled.");
        return nullptr;
    }
    int id = 0;
    if (!parseInt(input, id)) {
        printError("ID must be a whole number.");
        return nullptr;
    }
    const Expense* found = manager.findById(id);
    if (found == nullptr) printError("No expense found with ID " + std::to_string(id) + ".");
    return found;
}

void persist(const ExpenseManager& manager) {
    if (!manager.save()) printError(std::string("Could not save data to '") + kDataFile + "'.");
}

// ===========================================================================
// Display functions
// ===========================================================================

void printBanner() {
    std::cout << Color::BOLD << Color::CYAN
              << "\n  +--------------------------------------------+\n"
              << "  |      EXPENSE TRACKER  -  C++ CLI App       |\n"
              << "  +--------------------------------------------+" << Color::RESET << "\n";
}

void printMenu() {
    std::cout << "\n" << Color::BOLD << Color::MAGENTA << "  ---------- MAIN MENU ----------" << Color::RESET << "\n";
    const char* items[] = {"Add expense",         "View all expenses", "Update expense", "Delete expense",
                           "Search / Filter",     "Summary report",    "Exit"};
    for (int i = 0; i < 7; ++i) {
        std::cout << "   " << Color::YELLOW << (i + 1) << Color::RESET << ". " << items[i] << "\n";
    }
    std::cout << Color::MAGENTA << "  -------------------------------" << Color::RESET << "\n";
}

void printTable(const std::vector<Expense>& list) {
    const size_t wId = 4, wDate = 10, wCat = 13, wDesc = 26, wAmt = 16;
    const size_t totalWidth = wId + wDate + wCat + wDesc + wAmt + 8;   // 8 = spaces between columns

    std::cout << "\n" << Color::BOLD << Color::CYAN << "  " << padRight("ID", wId) << "  " << padRight("DATE", wDate)
              << "  " << padRight("CATEGORY", wCat) << "  " << padRight("DESCRIPTION", wDesc) << "  "
              << padLeft("AMOUNT", wAmt) << Color::RESET << "\n";
    std::cout << Color::GRAY << "  " << std::string(totalWidth, '-') << Color::RESET << "\n";

    long long sum = 0;
    for (const Expense& e : list) {
        sum += e.paise;
        std::cout << "  " << Color::YELLOW << padRight(std::to_string(e.id), wId) << Color::RESET << "  "
                  << padRight(e.date, wDate) << "  " << Color::MAGENTA << padRight(e.category, wCat) << Color::RESET
                  << "  " << padRight(e.description, wDesc) << "  " << Color::GREEN
                  << padLeft(formatMoney(e.paise), wAmt) << Color::RESET << "\n";
    }

    std::cout << Color::GRAY << "  " << std::string(totalWidth, '-') << Color::RESET << "\n";
    std::string label = "Total (" + std::to_string(list.size()) + (list.size() == 1 ? " record)" : " records)");
    std::cout << "  " << Color::BOLD << padRight(label, totalWidth - wAmt - 2) << "  " << Color::GREEN
              << padLeft(formatMoney(sum), wAmt) << Color::RESET << "\n";
}

// ===========================================================================
// Menu handlers (one function per menu option)
// ===========================================================================

void handleAdd(ExpenseManager& manager) {
    printHeading("ADD NEW EXPENSE");
    long long paise = promptAmount();
    std::string category = promptCategory();
    std::string description = promptDescription();
    std::string date = promptDate(todayDate());

    Expense added = manager.add(date, category, description, paise);
    persist(manager);
    printSuccess("Expense #" + std::to_string(added.id) + " added: " + formatMoney(added.paise) + " (" +
                 added.category + ", " + added.date + ")");
}

void handleView(const ExpenseManager& manager) {
    printHeading("ALL EXPENSES");
    if (manager.all().empty()) {
        printInfo("No expenses recorded yet. Choose option 1 to add your first one.");
        return;
    }
    printTable(manager.all());
}

void handleUpdate(ExpenseManager& manager) {
    printHeading("UPDATE EXPENSE");
    if (manager.all().empty()) {
        printInfo("Nothing to update yet.");
        return;
    }
    printTable(manager.all());
    std::cout << "\n";

    const Expense* selected = promptExistingExpense(manager);
    if (selected == nullptr) return;

    Expense current = *selected;   // copy, so we can safely edit the stored record later
    printInfo("Press Enter on any question to keep the current value.");

    long long paise = promptAmount(current.paise);
    std::string category = promptCategory(current.category);
    std::string description = promptDescription(current.description);
    std::string date = promptDate(current.date);

    manager.update(current.id, date, category, description, paise);
    persist(manager);
    printSuccess("Expense #" + std::to_string(current.id) + " updated.");
}

void handleDelete(ExpenseManager& manager) {
    printHeading("DELETE EXPENSE");
    if (manager.all().empty()) {
        printInfo("Nothing to delete yet.");
        return;
    }
    printTable(manager.all());
    std::cout << "\n";

    const Expense* selected = promptExistingExpense(manager);
    if (selected == nullptr) return;

    int id = selected->id;
    std::string summary = selected->description + " (" + formatMoney(selected->paise) + ")";
    if (!confirm("  Delete expense #" + std::to_string(id) + " - " + summary + "?")) {
        printInfo("Deletion cancelled. Nothing was changed.");
        return;
    }

    manager.remove(id);
    persist(manager);
    printSuccess("Expense #" + std::to_string(id) + " deleted.");
}

void handleSearch(const ExpenseManager& manager) {
    printHeading("SEARCH / FILTER");
    if (manager.all().empty()) {
        printInfo("No expenses recorded yet.");
        return;
    }
    std::cout << "   " << Color::YELLOW << "1" << Color::RESET << ". Filter by category\n"
              << "   " << Color::YELLOW << "2" << Color::RESET << ". Search by keyword in description\n"
              << "   " << Color::YELLOW << "3" << Color::RESET << ". Back to main menu\n";

    int choice = readChoice("  Choose (1-3): ", 1, 3);
    std::vector<Expense> results;

    if (choice == 1) {
        std::string category = promptCategory();
        results = manager.filterByCategory(category);
        if (results.empty()) {
            printInfo("No expenses found in category '" + category + "'.");
            return;
        }
    } else if (choice == 2) {
        std::string keyword;
        while (keyword.empty()) {
            keyword = trim(readLine("  Enter keyword: "));
            if (keyword.empty()) printError("Keyword cannot be empty.");
        }
        results = manager.searchByKeyword(keyword);
        if (results.empty()) {
            printInfo("No expenses match '" + keyword + "'.");
            return;
        }
    } else {
        return;
    }
    printTable(results);
}

void handleSummary(const ExpenseManager& manager) {
    printHeading("EXPENSE SUMMARY");
    const std::vector<Expense>& all = manager.all();
    if (all.empty()) {
        printInfo("No expenses recorded yet.");
        return;
    }

    long long total = manager.total();
    long long average = total / static_cast<long long>(all.size());
    const Expense* highest = &all[0];
    for (const Expense& e : all) {
        if (e.paise > highest->paise) highest = &e;
    }

    // Total for the current month (dates look like 2026-11-26, so compare the first 7 characters).
    std::string thisMonth = todayDate().substr(0, 7);
    long long monthTotal = 0;
    for (const Expense& e : all) {
        if (e.date.substr(0, 7) == thisMonth) monthTotal += e.paise;
    }

    std::cout << "  Total records   : " << all.size() << "\n";
    std::cout << "  Total spent     : " << Color::BOLD << Color::GREEN << formatMoney(total) << Color::RESET << "\n";
    std::cout << "  This month      : " << Color::GREEN << formatMoney(monthTotal) << Color::RESET << "\n";
    std::cout << "  Average expense : " << formatMoney(average) << "\n";
    std::cout << "  Highest expense : " << Color::RED << formatMoney(highest->paise) << Color::RESET << "  ("
              << highest->description << ", " << highest->date << ")\n";

    // Category breakdown, biggest spender first.
    std::vector<std::pair<std::string, long long>> rows;
    for (const auto& entry : manager.totalsByCategory()) rows.push_back(entry);
    std::sort(rows.begin(), rows.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    std::cout << "\n" << Color::BOLD << Color::CYAN << "  Spending by category" << Color::RESET << "\n";
    const int barWidth = 20;
    for (const auto& row : rows) {
        double percent = static_cast<double>(row.second) * 100.0 / static_cast<double>(total);
        int filled = static_cast<int>(percent / 100.0 * barWidth + 0.5);
        std::cout << "  " << Color::MAGENTA << padRight(row.first, 13) << Color::RESET << " ["
                  << Color::GREEN << std::string(filled, '#') << Color::GRAY << std::string(barWidth - filled, '.')
                  << Color::RESET << "] " << padLeft(percentText(percent), 6) << "  "
                  << padLeft(formatMoney(row.second), 16) << "\n";
    }
}

}  // namespace

// ===========================================================================
// Program entry point
// ===========================================================================

int main() {
#ifdef _WIN32
    // Turn on ANSI colour support in the Windows console.
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(console, &mode)) SetConsoleMode(console, mode | 0x0004);
#endif

    ExpenseManager manager(kDataFile);
    int skipped = manager.load();

    printBanner();
    if (!manager.all().empty()) {
        printInfo("Loaded " + std::to_string(manager.all().size()) + " saved expense(s) from " + kDataFile + ".");
    }
    if (skipped > 0) {
        printError(std::to_string(skipped) + " damaged line(s) in " + kDataFile + " were skipped.");
    }

    // Main loop: runs until the user picks "Exit".
    while (true) {
        printMenu();
        int choice = readChoice("  Enter your choice (1-7): ", 1, 7);

        switch (choice) {
            case 1: handleAdd(manager); break;
            case 2: handleView(manager); break;
            case 3: handleUpdate(manager); break;
            case 4: handleDelete(manager); break;
            case 5: handleSearch(manager); break;
            case 6: handleSummary(manager); break;
            case 7:
                persist(manager);
                std::cout << "\n" << Color::BOLD << Color::GREEN
                          << "  Thank you for using Expense Tracker. Goodbye!" << Color::RESET << "\n\n";
                return 0;
        }
    }
}
