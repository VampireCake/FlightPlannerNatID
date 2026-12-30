#include "Format.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstring>

namespace
{
    char decimalSign = ',';
    char thousandsSign = '.';

    // Slova s kvacicama i osnovno slovo kojim se zamjenjuju pri poredjenju
    struct LetterGroup
    {
        char base;
        const char* variants;
    };
    const LetterGroup cLetters[] = {
        { 'a', "ÀÁÂÃÄÅĀĂĄàáâãäåāăąÆæ" }, { 'c', "ÇĆĈĊČçćĉċč" }, { 'd', "ĎĐðďđÐ" }, { 'e', "ÈÉÊËĒĔĖĘĚèéêëēĕėęě" },
        { 'g', "ĜĞĠĢĝğġģ" }, { 'h', "ĤĦĥħ" }, { 'i', "ÌÍÎÏĨĪĬĮİìíîïĩīĭįı" }, { 'j', "Ĵĵ" }, { 'k', "Ķķ" }, { 'l', "ĹĻĽĿŁĺļľŀł" },
        { 'n', "ÑŃŅŇñńņň" }, { 'o', "ÒÓÔÕÖØŌŎŐòóôõöøōŏőŒœ" }, { 'r', "ŔŖŘŕŗř" }, { 's', "ŚŜŞŠȘśŝşšșß" }, { 't', "ŢŤŦȚţťŧț" },
        { 'u', "ÙÚÛÜŨŪŬŮŰŲùúûüũūŭůűų" }, { 'w', "Ŵŵ" }, { 'y', "ÝŶŸýÿŷ" }, { 'z', "ŹŻŽźżž" } };

    // Prvi bajt UTF-8 znaka govori koliko bajta znak ima
    size_t letterLength(unsigned char firstByte)
    {
        if (firstByte < 0x80) return 1;
        if (firstByte < 0xE0) return 2;
        if (firstByte < 0xF0) return 3;
        return 4;
    }

    std::string number(Cents cents, bool groupThousands)
    {
        const bool negative = cents < 0;
        long long value = negative ? -static_cast<long long>(cents) : cents;
        std::string whole = std::to_string(value / 100);
        if (groupThousands)
            for (int pos = static_cast<int>(whole.size()) - 3; pos > 0; pos -= 3)
                whole.insert(static_cast<size_t>(pos), 1, thousandsSign);
        char decimals[4];
        std::snprintf(decimals, sizeof(decimals), "%c%02d", decimalSign, static_cast<int>(value % 100));
        return (negative ? "-" : "") + whole + decimals;
    }
}

int fmt::dayNumber(const td::Date& date)
{
    const std::chrono::year_month_day day(std::chrono::year(date.getYear()), std::chrono::month(static_cast<unsigned>(date.getMonth())),
                                          std::chrono::day(static_cast<unsigned>(date.getDay())));
    return static_cast<int>(std::chrono::sys_days(day).time_since_epoch().count());
}

bool fmt::isSet(const td::Date& date)
{
    return date.getYear() > 1900 && date.getMonth() >= 1 && date.getDay() >= 1;
}

td::String fmt::date(const td::Date& date)
{
    char text[24];
    std::snprintf(text, sizeof(text), "%02d.%02d.%04d", date.getDay(), date.getMonth(), date.getYear());
    return td::String(text);
}

td::String fmt::shortDate(const td::Date& date)
{
    char text[24];
    std::snprintf(text, sizeof(text), "%02d.%02d.", date.getDay(), date.getMonth());
    return td::String(text);
}

std::string fmt::isoDate(const td::Date& date)
{
    char text[24];
    std::snprintf(text, sizeof(text), "%04d-%02d-%02d", date.getYear(), date.getMonth(), date.getDay());
    return text;
}

bool fmt::parseDate(const std::string& text, td::Date& date)
{
    int year = 0, month = 0, day = 0;
    char rest = 0;
    const std::string value = trim(text);
    if (std::sscanf(value.c_str(), "%4d-%2d-%2d%c", &year, &month, &day, &rest) != 3 &&
        std::sscanf(value.c_str(), "%2d.%2d.%4d%c", &day, &month, &year, &rest) < 3)
        return false;
    if (rest != 0 && rest != '.')
        return false;
    if (year < 1901 || year > 4000 || month < 1 || month > 12 || day < 1)
        return false;
    td::Date parsed(year, month, day);
    if (parsed.getDay() != day)     // td::Date bi 31.2. tiho pretvorio u 28.2.
        return false;
    date = parsed;
    return true;
}

void fmt::setLanguage(const td::String& language)
{
    const std::string name(language.c_str());
    decimalSign = name == "EN" ? '.' : ',';
    if (name == "EN")
        thousandsSign = ',';
    else if (name == "FR")
        thousandsSign = ' ';
    else
        thousandsSign = '.';
}

td::String fmt::money(Cents cents)
{
    return td::String((number(cents, true) + " EUR").c_str());
}

td::String fmt::amount(Cents cents)
{
    return td::String(number(cents, false).c_str());
}

bool fmt::parseMoney(const std::string& text, Cents& cents)
{
    std::string value = trim(text);
    if (value.size() > 3 && fold(td::String(value.substr(value.size() - 3).c_str())) == "eur")
        value = trim(value.substr(0, value.size() - 3));
    if (value.empty())
        return false;

    // Posljednja tacka ili zarez je decimalni znak samo ako iza njega stoje jedna ili dvije cifre
    long long whole = 0;
    int decimals = 0, nDecimals = -1;
    const size_t lastSign = value.find_last_of(".,");
    const bool hasDecimals = lastSign != std::string::npos && value.size() - lastSign - 1 <= 2;
    for (size_t i = 0; i < value.size(); ++i)
    {
        const char ch = value[i];
        if (hasDecimals && i == lastSign)
            nDecimals = 0;
        else if (ch >= '0' && ch <= '9')
        {
            if (nDecimals >= 0)
            {
                decimals = decimals * 10 + (ch - '0');
                ++nDecimals;
            }
            else
                whole = whole * 10 + (ch - '0');
        }
        else if (ch != '.' && ch != ',' && ch != ' ')
            return false;
        if (whole > cMaxAmount / 100)
            return false;
    }
    if (nDecimals == 1)
        decimals *= 10;
    const long long result = whole * 100 + decimals;
    if (result > cMaxAmount)
        return false;
    cents = static_cast<Cents>(result);
    return true;
}

td::String fmt::minutes(td::INT4 minutes)
{
    char text[32];
    if (minutes < 60)
        std::snprintf(text, sizeof(text), "%d min", minutes);
    else if (minutes % 60 == 0)
        std::snprintf(text, sizeof(text), "%d h", minutes / 60);
    else
        std::snprintf(text, sizeof(text), "%d h %d min", minutes / 60, minutes % 60);
    return td::String(text);
}

std::string fmt::trim(const std::string& text)
{
    const char* const blanks = " \t\r\n";
    const size_t first = text.find_first_not_of(blanks);
    if (first == std::string::npos)
        return std::string();
    return text.substr(first, text.find_last_not_of(blanks) - first + 1);
}

td::String fmt::trim(const td::String& text)
{
    return td::String(trim(std::string(text.c_str())).c_str());
}

std::string fmt::fold(const td::String& text)
{
    const std::string source(text.c_str());
    std::string result;
    for (size_t i = 0; i < source.size();)
    {
        std::string letter = source.substr(i, letterLength(static_cast<unsigned char>(source[i])));
        i += letter.size();
        if (letter.size() == 1)
            letter[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(letter[0])));
        else
            for (const LetterGroup& group : cLetters)
                if (std::strstr(group.variants, letter.c_str()))
                    letter = group.base;
        result += letter;
    }
    return trim(result);
}

std::vector<std::string> fmt::words(const std::string& text)
{
    std::vector<std::string> result;
    std::string word;
    for (const char ch : text)
    {
        // Bajtovi iznad 127 su dijelovi slova s kvacicama
        const bool isLetter = std::isalnum(static_cast<unsigned char>(ch)) || static_cast<unsigned char>(ch) > 127;
        if (isLetter)
            word += ch;
        else if (!word.empty())
        {
            result.push_back(word);
            word.clear();
        }
    }
    if (!word.empty())
        result.push_back(word);
    return result;
}

bool fmt::containsAll(const std::vector<std::string>& words, const std::vector<std::string>& wanted)
{
    for (const std::string& word : wanted)
        if (std::find(words.begin(), words.end(), word) == words.end())
            return false;
    return !wanted.empty();
}

bool fmt::samePlace(const td::String& a, const td::String& b)
{
    const std::vector<std::string> first = words(fold(a));
    const std::vector<std::string> second = words(fold(b));
    return containsAll(first, second) || containsAll(second, first);
}

td::String fmt::clip(const td::String& text, size_t nBytes)
{
    std::string value(text.c_str());
    if (value.size() <= nBytes)
        return text;
    size_t end = nBytes;
    while (end > 0 && (static_cast<unsigned char>(value[end]) & 0xC0) == 0x80)
        --end;
    return td::String(value.substr(0, end).c_str());
}
