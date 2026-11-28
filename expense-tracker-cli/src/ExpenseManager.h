// ExpenseManager.h
// Holds all expenses in memory and handles saving/loading them from a CSV file.
// This class contains the "logic + data" layer. It never prints or reads input,
// so the user-interface code in main.cpp stays separate from it.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "Expense.h"

class ExpenseManager {
public:
    explicit ExpenseManager(std::string filePath);

    // ---- File handling ----
    int load();              // reads the CSV file; returns number of damaged lines skipped
    bool save() const;       // writes every expense to the CSV file; false on failure

    // ---- CRUD operations ----
    Expense add(const std::string& date, const std::string& category,
                const std::string& description, long long paise);
    bool update(int id, const std::string& date, const std::string& category,
                const std::string& description, long long paise);
    bool remove(int id);
    const Expense* findById(int id) const;   // nullptr when the id does not exist

    // ---- Queries ----
    const std::vector<Expense>& all() const { return expenses_; }
    std::vector<Expense> filterByCategory(const std::string& category) const;
    std::vector<Expense> searchByKeyword(const std::string& keyword) const;
    long long total() const;
    std::map<std::string, long long> totalsByCategory() const;

    // Fixed list of categories the user can choose from.
    static const std::vector<std::string>& categories();

private:
    std::string filePath_;
    std::vector<Expense> expenses_;
    int nextId_ = 1;

    bool parseLine(const std::string& line, Expense& out) const;
};
