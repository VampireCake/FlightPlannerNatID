#include "Csv.h"
#include "Format.h"
#include <istream>
#include <ostream>

namespace
{
    const char* const cBom = "\xEF\xBB\xBF";     // bez ovoga Excel pogresno prikaze kvacice
    const char* const cKinds[cTransportKinds] = { "plane", "bus", "train", "ship", "other" };

    void writeRow(std::ostream& out, const std::vector<std::string>& fields)
    {
        for (size_t i = 0; i < fields.size(); ++i)
            out << (i ? ";" : "") << csv::quote(fields[i]);
        out << "\r\n";
    }
}

std::string csv::quote(const std::string& field)
{
    if (field.find_first_of(";\"\r\n") == std::string::npos)
        return field;
    std::string result = "\"";
    for (const char ch : field)
    {
        if (ch == '"')
            result += '"';
        result += ch;
    }
    return result + "\"";
}

std::vector<std::string> csv::split(const std::string& line)
{
    std::vector<std::string> fields(1);
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i)
    {
        const char ch = line[i];
        if (quoted)
        {
            if (ch != '"')
                fields.back() += ch;
            else if (i + 1 < line.size() && line[i + 1] == '"')
                fields.back() += line[++i];
            else
                quoted = false;
        }
        else if (ch == '"')
            quoted = true;
        else if (ch == ';')
            fields.emplace_back();
        else
            fields.back() += ch;
    }
    return fields;
}

void csv::writeTransports(std::ostream& out, const PlanData& data)
{
    out << cBom;
    writeRow(out, { "city", "direction", "type", "from", "to", "date", "price_eur", "extra_eur", "note" });
    for (const auto& t : data.transports)
    {
        const City* city = findByID(data.cities, t.cityID);
        const int kind = static_cast<int>(t.kind);
        writeRow(out, { city ? city->name.c_str() : "",
                        t.direction == Direction::Outbound ? "outbound" : "return",
                        cKinds[kind >= 0 && kind < cTransportKinds ? kind : cTransportKinds - 1],
                        t.origin.c_str(), t.destination.c_str(), fmt::isoDate(t.date),
                        fmt::amount(t.price).c_str(), fmt::amount(t.extra).c_str(), t.note.c_str() });
    }
}

CsvImportResult csv::readTransports(std::istream& in)
{
    CsvImportResult result;
    std::string line;
    for (int lineNo = 1; std::getline(in, line); ++lineNo)
    {
        if (lineNo == 1 && line.compare(0, 3, cBom) == 0)
            line.erase(0, 3);
        if (fmt::trim(line).empty())
            continue;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        std::vector<std::string> f = split(line);
        for (auto& field : f)
            field = fmt::trim(field);
        if (lineNo == 1 && f[0] == "city")
            continue;                       // zaglavlje

        Transport t;
        bool ok = f.size() >= 8 && !f[0].empty() && !f[3].empty() && !f[4].empty();
        if (ok)
        {
            ok = false;
            for (int kind = 0; kind < cTransportKinds; ++kind)
                if (f[2] == cKinds[kind])
                {
                    t.kind = static_cast<TransportKind>(kind);
                    ok = true;
                }
        }
        ok = ok && (f[1] == "outbound" || f[1] == "return") && fmt::parseDate(f[5], t.date) &&
             fmt::parseMoney(f[6], t.price) && (f[7].empty() || fmt::parseMoney(f[7], t.extra));
        if (!ok)
        {
            result.badLines.push_back(lineNo);
            continue;
        }
        t.direction = f[1] == "outbound" ? Direction::Outbound : Direction::Return;
        t.origin = f[3].c_str();
        t.destination = f[4].c_str();
        if (f.size() > 8)
            t.note = f[8].c_str();
        result.rows.push_back(ImportedTransport{ td::String(f[0].c_str()), t });
    }
    return result;
}

void csv::writeTrips(std::ostream& out, const std::vector<Trip>& trips, const Translate& translate)
{
    std::vector<std::string> header;
    for (const char* key : { "city", "colOutbound", "colReturn", "nights", "colFrom", "colTo", "stayName", "costTickets",
                             "costExtras", "costLodging", "costTransfers", "total", "colWaiting", "colVehicles" })
        header.push_back(translate(key).c_str());
    out << cBom;
    writeRow(out, header);
    for (const auto& t : trips)
        writeRow(out, { t.city.name.c_str(), fmt::isoDate(t.outbound.date), fmt::isoDate(t.inbound.date),
                        std::to_string(t.nights), t.outbound.origin.c_str(), t.outbound.destination.c_str(),
                        t.stay.name.c_str(), fmt::amount(t.tickets).c_str(), fmt::amount(t.extras).c_str(),
                        fmt::amount(t.lodging).c_str(), fmt::amount(t.transfers).c_str(), fmt::amount(t.total).c_str(),
                        std::to_string(t.waitMinutes), std::to_string(t.vehicles) });
}
