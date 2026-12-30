#include "PlaceCatalog.h"
#include "Format.h"
#include <fo/FileOperations.h>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

// Gruba podjela po koordinatama, da radi i za gradove koje korisnik sam unese
Region regionOf(double lat, double lon)
{
    if (lon < -30)
        return lat > 13 ? Region::NorthAmerica : Region::SouthAmerica;
    if (lat >= 34.5 && lon <= 45)
        return Region::Europe;
    if (lat < -10 && lon > 112)
        return Region::Australia;
    // Granica Afrike i Azije ide koso, niz Crveno more
    const double redSea = lat > 28 ? 34.4 : 34.4 + (28 - lat) * 0.57;
    if (lon < redSea || (lat < 0 && lon < 60))
        return Region::Africa;
    return Region::Asia;
}

bool PlaceCatalog::load(const td::String& fileName)
{
    _places.clear();
    std::ifstream file;
    if (!fo::openExistingBinaryFile(file, fileName))
        return false;

    std::string line;
    while (std::getline(file, line))
    {
        line = fmt::trim(line);
        if (line.empty() || line[0] == '#')
            continue;
        std::vector<std::string> fields;
        std::stringstream row(line);
        for (std::string field; std::getline(row, field, ';');)
            fields.push_back(field);
        if (fields.size() != 6)
            continue;

        Place place;
        place.isAirport = fields[0] == "A";
        place.name = fields[1].c_str();
        place.country = fields[3].c_str();
        // Koordinate se citaju rucno: strtod bi zavisio od regionalnih postavki sistema
        std::istringstream lat(fields[4]), lon(fields[5]);
        lat.imbue(std::locale::classic());
        lon.imbue(std::locale::classic());
        if (!(lat >> place.lat) || !(lon >> place.lon))
            continue;

        place.keys.push_back(fmt::fold(place.name));
        if (place.isAirport)
            place.cityName = fields[2].c_str();
        else
        {
            place.cityName = place.name;
            std::stringstream aliases(fields[2]);
            for (std::string alias; std::getline(aliases, alias, ',');)
                place.keys.push_back(fmt::fold(td::String(alias.c_str())));
        }
        _places.push_back(place);
    }
    return !_places.empty();
}

const Place* PlaceCatalog::find(const td::String& text) const
{
    const std::string key = fmt::fold(text);
    if (key.empty())
        return nullptr;
    for (const auto& place : _places)
        if (std::find(place.keys.begin(), place.keys.end(), key) != place.keys.end())
            return &place;

    // IATA kod kao posebna rijec, npr. "Berlin BER". Mora biti napisan velikim slovima.
    const std::vector<std::string> rawWords = fmt::words(text.c_str());
    for (const Place& place : _places)
        if (place.isAirport && std::find(rawWords.begin(), rawWords.end(), place.name.c_str()) != rawWords.end())
            return &place;

    // Naziv grada unutar duzeg naziva, npr. "Berlin Hauptbahnhof"
    const std::vector<std::string> textWords = fmt::words(key);
    for (const auto& place : _places)
    {
        if (place.isAirport)
            continue;
        for (const std::string& name : place.keys)
            if (fmt::containsAll(textWords, fmt::words(name)))
                return &place;
    }
    return nullptr;
}
