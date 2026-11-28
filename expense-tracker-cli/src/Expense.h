// Expense.h
// The data model: one Expense object = one line in the expenses file.
#pragma once

#include <string>

struct Expense {
    int id = 0;                 // unique number, never reused while the program runs
    std::string date;           // format YYYY-MM-DD (ISO), so dates sort as plain text
    std::string category;       // one of ExpenseManager::categories()
    std::string description;    // short note, e.g. "Lunch at canteen"
    long long paise = 0;        // amount in paise (1 Rs = 100 paise)
                                // Stored as an integer to avoid floating-point errors.
};
