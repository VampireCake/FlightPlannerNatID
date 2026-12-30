//
//  Pretvaranje datuma, novca i teksta. Bez GUI-a.
//
#pragma once
#include "Model.h"
#include <string>
#include <vector>

namespace fmt
{
    // Decimalni znak i znak za hiljade, isti kao u natID Regionals datotekama
    void setLanguage(const td::String& language);

    // Broj dana od 1.1.1970. Razlika dva broja je broj nocenja (radi i preko Nove godine).
    int dayNumber(const td::Date& date);
    bool isSet(const td::Date& date);

    td::String date(const td::Date& date);          // 05.03.2027, isto kao u natID poljima za datum
    td::String shortDate(const td::Date& date);     // 05.03.
    std::string isoDate(const td::Date& date);      // 2027-03-05, tako se cuva u bazi
    bool parseDate(const std::string& text, td::Date& date);    // ISO ili dd.mm.gggg

    td::String money(Cents cents);                  // 1.234,50 EUR
    td::String amount(Cents cents);                 // 1234,50
    bool parseMoney(const std::string& text, Cents& cents);     // prihvata tacku i zarez
    td::String minutes(td::INT4 minutes);           // 1 h 25 min

    std::string trim(const std::string& text);
    td::String trim(const td::String& text);
    // Mala slova bez kvacica: "Beč" i "bec" su isto
    std::string fold(const td::String& text);
    std::vector<std::string> words(const std::string& text);
    bool containsAll(const std::vector<std::string>& words, const std::vector<std::string>& wanted);
    // Ista stanica: jedan naziv sadrzi sve rijeci drugog ("BER" i "Berlin BER")
    bool samePlace(const td::String& a, const td::String& b);
    // Skracuje tekst na najvise nBytes bajta, a da ne presijece UTF-8 znak
    td::String clip(const td::String& text, size_t nBytes);
}
