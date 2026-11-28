// ExpenseManager.cpp
#include "ExpenseManager.h"

#include <algorithm>
#include <fstream>

#include "Validation.h"

using namespace validation;

namespace {

// Split "a,b,c" into {"a", "b", "c"}. Empty fields are kept.
std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> parts;
    std::string current;
    for (char c : line) {
        if (c == delimiter) {
            parts.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    parts.push_back(current);
    return parts;
}

}  // namespace

ExpenseManager::ExpenseManager(std::string filePath) : filePath_(std::move(filePath)) {}

const std::vector<std::string>& ExpenseManager::categories() {
    static const std::vector<std::string> list = {
        "Food", "Travel", "Shopping", "Bills", "Education", "Health", "Entertainment", "Other"};
    return list;
}

// ---------------------------------------------------------------------------
// File handling
// ---------------------------------------------------------------------------

// Turns one CSV line into an Expense. Returns false if the line is damaged.
// File format:  id,date,category,description,amount
bool ExpenseManager::parseLine(const std::string& line, Expense& out) const {
    std::vector<std::string> fields = split(line, ',');
    if (fields.size() != 5) return false;

    int id = 0;
    long long paise = 0;
    if (!parseInt(fields[0], id) || id <= 0) return false;
    if (findById(id) != nullptr) return false;               // duplicate id
    if (!isValidDate(fields[1])) return false;
    if (trim(fields[3]).empty()) return false;
    if (!parseAmount(fields[4], paise)) return false;

    // Unknown categories are not rejected, they simply become "Other".
    const auto& cats = categories();
    std::string category = trim(fields[2]);
    if (std::find(cats.begin(), cats.end(), category) == cats.end()) category = "Other";

    out = Expense{id, fields[1], category, trim(fields[3]), paise};
    return true;
}

int ExpenseManager::load() {
    expenses_.clear();
    nextId_ = 1;

    std::ifstream in(filePath_);
    if (!in) return 0;   // no file yet = first run, nothing to load

    std::string line;
    int skipped = 0;
    bool firstLine = true;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();   // Windows line endings
        if (trim(line).empty()) continue;

        if (firstLine) {                                             // skip the header row
            firstLine = false;
            if (line.rfind("id,", 0) == 0) continue;
        }

        Expense e;
        if (parseLine(line, e)) {
            expenses_.push_back(e);
            nextId_ = std::max(nextId_, e.id + 1);
        } else {
            ++skipped;
        }
    }
    return skipped;
}

bool ExpenseManager::save() const {
    std::ofstream out(filePath_, std::ios::trunc);
    if (!out) return false;

    out << "id,date,category,description,amount\n";
    for (const Expense& e : expenses_) {
        out << e.id << ',' << e.date << ',' << e.category << ',' << e.description << ','
            << formatAmount(e.paise) << '\n';
    }
    return out.good();
}

// ---------------------------------------------------------------------------
// CRUD operations
// ---------------------------------------------------------------------------

Expense ExpenseManager::add(const std::string& date, const std::string& category,
                            const std::string& description, long long paise) {
    Expense e{nextId_++, date, category, sanitizeText(description), paise};
    expenses_.push_back(e);
    return e;
}

bool ExpenseManager::update(int id, const std::string& date, const std::string& category,
                            const std::string& description, long long paise) {
    auto it = std::find_if(expenses_.begin(), expenses_.end(),
                           [id](const Expense& e) { return e.id == id; });
    if (it == expenses_.end()) return false;

    it->date = date;
    it->category = category;
    it->description = sanitizeText(description);
    it->paise = paise;
    return true;
}

bool ExpenseManager::remove(int id) {
    auto it = std::remove_if(expenses_.begin(), expenses_.end(),
                             [id](const Expense& e) { return e.id == id; });
    if (it == expenses_.end()) return false;
    expenses_.erase(it, expenses_.end());
    return true;
}

const Expense* ExpenseManager::findById(int id) const {
    auto it = std::find_if(expenses_.begin(), expenses_.end(),
                           [id](const Expense& e) { return e.id == id; });
    return it == expenses_.end() ? nullptr : &(*it);
}

// ---------------------------------------------------------------------------
// Queries
// ---------------------------------------------------------------------------

std::vector<Expense> ExpenseManager::filterByCategory(const std::string& category) const {
    std::vector<Expense> result;
    for (const Expense& e : expenses_) {
        if (e.category == category) result.push_back(e);
    }
    return result;
}

std::vector<Expense> ExpenseManager::searchByKeyword(const std::string& keyword) const {
    std::vector<Expense> result;
    std::string needle = toLower(keyword);
    for (const Expense& e : expenses_) {
        if (toLower(e.description).find(needle) != std::string::npos) result.push_back(e);
    }
    return result;
}

long long ExpenseManager::total() const {
    long long sum = 0;
    for (const Expense& e : expenses_) sum += e.paise;
    return sum;
}

std::map<std::string, long long> ExpenseManager::totalsByCategory() const {
    std::map<std::string, long long> totals;
    for (const Expense& e : expenses_) totals[e.category] += e.paise;
    return totals;
}
