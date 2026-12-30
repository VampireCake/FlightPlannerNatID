//
//  CSV izvoz i uvoz. CSV je obicna tekstualna tabela (jedan red = jedan zapis, polja odvojena
//  sa ';'), pa je otvaraju Excel i LibreOffice.
//
#pragma once
#include "TripPlanner.h"
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

struct CsvImportResult
{
    std::vector<ImportedTransport> rows;
    std::vector<int> badLines;      // redni brojevi neispravnih redova
};

namespace csv
{
    using Translate = std::function<td::String(const char*)>;

    std::string quote(const std::string& field);
    std::vector<std::string> split(const std::string& line);

    // Prevozne opcije: isti format se moze ponovo uvesti
    void writeTransports(std::ostream& out, const PlanData& data);
    CsvImportResult readTransports(std::istream& in);
    // Rezultati pretrage, za poredjenje u tabelarnom programu
    void writeTrips(std::ostream& out, const std::vector<Trip>& trips, const Translate& translate);
}
