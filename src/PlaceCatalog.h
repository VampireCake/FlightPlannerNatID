//
//  Lokalni katalog gradova i aerodroma s koordinatama (res/data/places.csv).
//
#pragma once
#include "Model.h"
#include <string>
#include <vector>

struct Place
{
    bool isAirport = false;
    td::String name;            // grad ili IATA kod
    td::String cityName;        // grad kojem aerodrom pripada
    td::String country;
    double lat = 0;
    double lon = 0;
    std::vector<std::string> keys;  // svi nazivi, malim slovima i bez kvacica
};

// Dio svijeta odredjuje kuda avion leti kad cilj nije na karti Evrope
enum class Region { Europe, NorthAmerica, SouthAmerica, Africa, Asia, Australia };
Region regionOf(double lat, double lon);

class PlaceCatalog
{
    std::vector<Place> _places;
public:
    bool load(const td::String& fileName);
    const std::vector<Place>& places() const { return _places; }
    // Trazi mjesto po nazivu, drugom nazivu ili IATA kodu: "Beč", "Vienna", "VIE", "Beč VIE"
    const Place* find(const td::String& text) const;
};
