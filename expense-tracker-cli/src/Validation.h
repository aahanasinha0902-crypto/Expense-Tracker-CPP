// Validation.h
// Small, reusable helper functions for checking and formatting user input.
// None of these functions print anything or talk to the user, which keeps
// them easy to test (see the Unit Testing task of the internship).
#pragma once

#include <string>

namespace validation {

std::string trim(const std::string& text);           // remove spaces at both ends
std::string toLower(std::string text);               // "Food" -> "food"
std::string sanitizeText(const std::string& text);   // remove commas/newlines (CSV safety)

bool parseInt(const std::string& text, int& out);    // whole numbers only, no signs
bool parseAmount(const std::string& text, long long& paise);  // "250", "99.5", "12.75"
bool isValidDate(const std::string& date);           // strict YYYY-MM-DD, leap years handled
std::string todayDate();                             // today's date as YYYY-MM-DD

std::string formatAmount(long long paise);           // 12575  -> "125.75"       (for the file)
std::string formatMoney(long long paise);            // 12575  -> "Rs. 125.75"   (for the screen)
                                                     // 12345678 -> "Rs. 1,23,456.78" (Indian grouping)
}  // namespace validation
