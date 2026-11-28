// Validation.cpp
#include "Validation.h"

#include <algorithm>
#include <cctype>
#include <ctime>

namespace validation {

namespace {

// True if every character in the text is a digit 0-9.
bool allDigits(const std::string& text) {
    return std::all_of(text.begin(), text.end(),
                       [](unsigned char c) { return std::isdigit(c) != 0; });
}

// Two-digit number with a leading zero, e.g. 5 -> "05".
std::string twoDigits(long long n) {
    return (n < 10 ? "0" : "") + std::to_string(n);
}

// Indian digit grouping: 1234567 -> "12,34,567".
std::string groupIndian(long long n) {
    std::string digits = std::to_string(n);
    if (digits.size() <= 3) return digits;

    std::string lastThree = digits.substr(digits.size() - 3);
    std::string rest = digits.substr(0, digits.size() - 3);

    std::string grouped;
    int count = 0;
    for (int i = static_cast<int>(rest.size()) - 1; i >= 0; --i) {
        grouped.insert(grouped.begin(), rest[i]);
        if (++count % 2 == 0 && i != 0) grouped.insert(grouped.begin(), ',');
    }
    return grouped + "," + lastThree;
}

}  // namespace

std::string trim(const std::string& text) {
    size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) ++start;
    size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(start, end - start);
}

std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::string sanitizeText(const std::string& text) {
    // Commas would break the CSV file, so they are replaced with spaces.
    // Repeated spaces are squeezed into one, so "a, b" becomes "a b".
    std::string cleaned;
    bool lastWasSpace = false;
    for (char c : text) {
        bool isSeparator = (c == ',' || c == '\n' || c == '\r' || c == '\t' || c == ' ');
        if (isSeparator) {
            if (!lastWasSpace) cleaned += ' ';
            lastWasSpace = true;
        } else {
            cleaned += c;
            lastWasSpace = false;
        }
    }
    return trim(cleaned);
}

bool parseInt(const std::string& text, int& out) {
    std::string t = trim(text);
    if (t.empty() || t.size() > 9 || !allDigits(t)) return false;
    out = std::stoi(t);
    return true;
}

bool parseAmount(const std::string& text, long long& paise) {
    std::string t = trim(text);
    if (t.empty()) return false;

    // Split "125.75" into whole = "125" and fraction = "75".
    size_t dot = t.find('.');
    std::string whole = (dot == std::string::npos) ? t : t.substr(0, dot);
    std::string fraction = (dot == std::string::npos) ? "" : t.substr(dot + 1);

    if (dot != std::string::npos && fraction.empty()) return false;  // "5." is not allowed
    if (whole.size() > 7 || fraction.size() > 2) return false;      // max 9999999.99, 2 decimals
    if (!allDigits(whole) || !allDigits(fraction)) return false;     // rejects "-5", "1e3", "abc", "1.2.3"

    long long rupees = whole.empty() ? 0 : std::stoll(whole);
    long long extra = 0;
    if (fraction.size() == 1) extra = (fraction[0] - '0') * 10;      // ".5" means 50 paise
    if (fraction.size() == 2) extra = std::stoll(fraction);

    long long total = rupees * 100 + extra;
    if (total <= 0) return false;                                    // amount must be positive
    paise = total;
    return true;
}

bool isValidDate(const std::string& date) {
    // Shape check: 4 digits, '-', 2 digits, '-', 2 digits
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    for (size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) return false;
    }

    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));
    if (year < 2000 || year > 2100 || month < 1 || month > 12) return false;

    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDay = daysInMonth[month - 1];
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (month == 2 && leapYear) maxDay = 29;

    return day >= 1 && day <= maxDay;
}

std::string todayDate() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", local);
    return buffer;
}

std::string formatAmount(long long paise) {
    return std::to_string(paise / 100) + "." + twoDigits(paise % 100);
}

std::string formatMoney(long long paise) {
    return "Rs. " + groupIndian(paise / 100) + "." + twoDigits(paise % 100);
}

}  // namespace validation
