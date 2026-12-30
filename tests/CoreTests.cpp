//
//  Testovi logike i baze (bez GUI-a). Ukljucuju se sa -DFLIGHTPLANNER_BUILD_TESTS=ON.
//  Pokretanje: coreTests <folder res/data>
//
#include "../src/Csv.h"
#include "../src/Database.h"
#include "../src/Format.h"
#include "../src/PlaceCatalog.h"
#include "../src/ShareCode.h"
#include "../src/TripPlanner.h"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

static int nFailed = 0, nPassed = 0;
#define CHECK(expr) do { if (expr) ++nPassed; else { ++nFailed; std::cout << "PAD: " << __LINE__ << ": " #expr "\n"; } } while (0)

static std::string str(const td::String& s) { return s.c_str(); }

static void testFormat()
{
    CHECK(fmt::dayNumber(td::Date(1970, 1, 1)) == 0);
    CHECK(fmt::dayNumber(td::Date(2028, 3, 1)) - fmt::dayNumber(td::Date(2028, 2, 28)) == 2);
    CHECK(fmt::dayNumber(td::Date(2027, 1, 2)) - fmt::dayNumber(td::Date(2026, 12, 30)) == 3);
    td::Date d;
    CHECK(fmt::parseDate("2027-04-09", d) && d == td::Date(2027, 4, 9));
    CHECK(fmt::parseDate("9.4.2027.", d) && d == td::Date(2027, 4, 9));
    CHECK(!fmt::parseDate("2027-02-31", d) && !fmt::parseDate("sutra", d) && !fmt::parseDate("", d));

    CHECK(str(fmt::date(td::Date(2027, 4, 9))) == "09.04.2027" && str(fmt::shortDate(td::Date(2027, 4, 9))) == "09.04.");
    // Jezik mijenja samo zapis brojeva; datum je uvijek kao u natID poljima
    fmt::setLanguage("EN");
    CHECK(str(fmt::date(td::Date(2027, 4, 9))) == "09.04.2027" && str(fmt::money(123450)) == "1,234.50 EUR");
    fmt::setLanguage("SE");
    CHECK(str(fmt::money(123450)) == "1.234,50 EUR");
    fmt::setLanguage("BA");
    CHECK(str(fmt::money(123450)) == "1.234,50 EUR");
    CHECK(str(fmt::money(5)) == "0,05 EUR");
    Cents c = 0;
    CHECK(fmt::parseMoney("12,5", c) && c == 1250);
    CHECK(fmt::parseMoney("12.05", c) && c == 1205);
    CHECK(fmt::parseMoney("1.234,50 EUR", c) && c == 123450);
    CHECK(fmt::parseMoney("1.234", c) && c == 123400);
    CHECK(!fmt::parseMoney("-5", c) && !fmt::parseMoney("abc", c) && !fmt::parseMoney("99999999", c));

    CHECK(fmt::fold("BEČ Đurđevac Šž") == "bec durdevac sz");
    CHECK(fmt::fold("München Zürich Łódź") == "munchen zurich lodz");
    CHECK(fmt::samePlace("BER", "Berlin BER") && fmt::samePlace("berlin ber", "BER"));
    CHECK(!fmt::samePlace("Berlin ZOB", "Berlin BER") && !fmt::samePlace("", "Berlin"));
    CHECK(str(fmt::clip("ačč", 4)) == "ač");
    CHECK(str(fmt::minutes(85)) == "1 h 25 min" && str(fmt::minutes(60)) == "1 h");
}

static Transport option(int id, int city, Direction dir, const char* from, const char* to, td::Date date, Cents price, Cents extra = 0)
{
    Transport t;
    t.id = id; t.cityID = city; t.direction = dir; t.origin = from; t.destination = to;
    t.date = date; t.price = price; t.extra = extra;
    return t;
}

static void testPlanner()
{
    PlanData data;
    City berlin; berlin.id = 1; berlin.name = "Berlin"; berlin.nightPrice = 5000;
    City rome; rome.id = 2; rome.name = "Rim"; rome.nightPrice = 1000;
    data.cities = { berlin, rome };
    data.transports = {
        option(1, 1, Direction::Outbound, "Sarajevo", "Berlin BER", td::Date(2027, 4, 9), 6000, 1000),
        option(2, 1, Direction::Return, "Berlin BER", "Sarajevo", td::Date(2027, 4, 12), 5000),
        option(3, 1, Direction::Return, "Berlin BER", "Sarajevo", td::Date(2027, 4, 5), 100),     // prije polaska
        option(4, 2, Direction::Return, "Rim", "Sarajevo", td::Date(2027, 4, 12), 100) };         // drugi grad

    TripFilter filter;
    auto trips = TripPlanner::plan(data, filter);
    CHECK(trips.size() == 1);
    CHECK(trips[0].nights == 3 && trips[0].total == 6000 + 1000 + 5000 + 3 * 5000);

    // Lokalni prevoz: 559 je najjeftiniji, taksi ima najmanje cekanja, a voz ide samo u dolasku
    Transfer bus; bus.id = 1; bus.cityID = 1; bus.station = "BER"; bus.line = "559 + U7"; bus.price = 1000;
    bus.waitMinutes = 15; bus.travelMinutes = 40; bus.vehicles = 2;
    Transfer taxi = bus; taxi.id = 2; taxi.kind = TransferKind::Taxi; taxi.price = 4000; taxi.waitMinutes = 3; taxi.vehicles = 1;
    Transfer train = bus; train.id = 3; train.price = 1200; train.waitMinutes = 20; train.vehicles = 1; train.use = TransferUse::Arrival;
    Transfer elsewhere = bus; elsewhere.id = 4; elsewhere.station = "Berlin ZOB"; elsewhere.price = 1;
    Transfer otherStay = bus; otherStay.id = 5; otherStay.stayID = 77; otherStay.price = 1;
    data.transfers = { bus, taxi, train, elsewhere, otherStay };
    trips = TripPlanner::plan(data, filter);
    CHECK(trips[0].arrival.id == 1 && trips[0].departure.id == 1 && trips[0].transfers == 2000);
    CHECK(trips[0].total == 27000 + 2000 && trips[0].waitMinutes == 30 && trips[0].vehicles == 6);
    filter.transferFirst = TransferSort::Waiting;
    trips = TripPlanner::plan(data, filter);
    CHECK(trips[0].arrival.id == 2 && trips[0].departure.id == 2);
    filter.transferFirst = TransferSort::Vehicles; filter.transferSecond = TransferSort::Price;
    trips = TripPlanner::plan(data, filter);
    CHECK(trips[0].arrival.id == 3 && trips[0].departure.id == 2);
    filter.useTransfers = false;
    CHECK(TripPlanner::plan(data, filter)[0].total == 27000);

    // Granice su ukljucive
    filter.maxCost = 27000; CHECK(TripPlanner::plan(data, filter).size() == 1);
    filter.maxCost = 26999; CHECK(TripPlanner::plan(data, filter).empty());
    filter.maxCost = 0;
    filter.minNights = 3; filter.maxNights = 3; CHECK(TripPlanner::plan(data, filter).size() == 1);
    filter.minNights = 4; filter.maxNights = 9; CHECK(TripPlanner::plan(data, filter).empty());
    filter.minNights = 0;
    filter.useEarliest = filter.useLatest = true;
    filter.earliest = td::Date(2027, 4, 9); filter.latest = td::Date(2027, 4, 12);
    CHECK(TripPlanner::plan(data, filter).size() == 1);
    filter.earliest = td::Date(2027, 4, 10); CHECK(TripPlanner::plan(data, filter).empty());

    // Vise smjestaja i sortiranje
    filter = TripFilter();
    filter.useTransfers = false;
    Stay hotel; hotel.id = 1; hotel.cityID = 1; hotel.nightPrice = 9000;
    Stay hostel; hostel.id = 2; hostel.cityID = 1; hostel.nightPrice = 2000;
    data.stays = { hotel, hostel };
    trips = TripPlanner::plan(data, filter);
    CHECK(trips.size() == 1 && trips[0].stay.id == 2);
    filter.allStays = true;
    data.transports.push_back(option(5, 1, Direction::Return, "Berlin BER", "Sarajevo", td::Date(2027, 4, 14), 5000));
    trips = TripPlanner::plan(data, filter);
    CHECK(trips.size() == 4 && trips[0].total <= trips[1].total && trips[2].total <= trips[3].total);
    TripPlanner::sort(trips, TripSort::LongestStay);
    CHECK(trips[0].nights == 5 && trips[0].stay.id == 2 && trips[3].nights == 3);
    TripPlanner::sort(trips, TripSort::ShortestStay);
    CHECK(trips[0].nights == 3 && trips[0].stay.id == 2);
}

static void testStatus()
{
    PlanData data;
    CHECK(TripPlanner::nextStep(data) == NextStep::AddCity);
    City berlin; berlin.id = 1; berlin.name = "Berlin";
    data.cities = { berlin };
    CHECK(TripPlanner::nextStep(data) == NextStep::AddTransport);

    data.transports = {
        option(1, 1, Direction::Outbound, "Sarajevo", "Berlin", td::Date(2027, 4, 9), 100),
        option(2, 1, Direction::Return, "Berlin", "Sarajevo", td::Date(2027, 4, 5), 100) };       // prije polaska
    CityStatus status = TripPlanner::cityStatus(data, berlin);
    CHECK(status.outbounds == 1 && status.returns == 1 && status.combinations == 0 && !status.hasNightPrice);
    CHECK(TripPlanner::nextStep(data) == NextStep::AddTransport);

    data.transports.push_back(option(3, 1, Direction::Return, "Berlin", "Sarajevo", td::Date(2027, 4, 12), 100));
    data.transports.push_back(option(4, 1, Direction::Outbound, "Sarajevo", "Berlin", td::Date(2027, 4, 12), 100));
    data.transports.push_back(option(5, 2, Direction::Outbound, "Sarajevo", "Rim", td::Date(2027, 4, 1), 100));   // drugi grad
    Stay hotel; hotel.id = 1; hotel.cityID = 1; hotel.nightPrice = 5000;
    data.stays = { hotel };
    status = TripPlanner::cityStatus(data, berlin);
    CHECK(status.outbounds == 2 && status.returns == 2 && status.combinations == 2 && status.hasNightPrice);
    CHECK(TripPlanner::nextStep(data) == NextStep::CompareTrips);
}

static void testCatalog(const std::string& dataDir)
{
    PlaceCatalog catalog;
    CHECK(catalog.load((dataDir + "/places.csv").c_str()));
    const Place* p = catalog.find("Beč");
    CHECK(p && !p->isAirport && p == catalog.find("wien") && p == catalog.find("VIENNA"));
    p = catalog.find("Berlin BER");
    CHECK(p && p->isAirport && str(p->name) == "BER" && std::fabs(p->lat - 52.37) < 0.1);
    p = catalog.find("Berlin Hauptbahnhof");
    CHECK(p && !p->isAirport && str(p->name) == "Berlin");
    // Cilj van Evrope odredjuje smjer u kojem avion izlazi sa karte
    const auto region = [&catalog](const char* name)
    {
        const Place* place = catalog.find(name);
        return place ? regionOf(place->lat, place->lon) : Region::Europe;
    };
    CHECK(region("New York") == Region::NorthAmerica && region("Kankun") == Region::NorthAmerica && region("JFK") == Region::NorthAmerica);
    CHECK(region("Lima") == Region::SouthAmerica && region("Rio de Janeiro") == Region::SouthAmerica);
    CHECK(region("Kairo") == Region::Africa && region("Cape Town") == Region::Africa && region("Adis Abeba") == Region::Africa &&
          region("Marakeš") == Region::Africa && region("Zanzibar") == Region::Africa);
    CHECK(region("Dubai") == Region::Asia && region("Tokio") == Region::Asia && region("Džeda") == Region::Asia &&
          region("Aman") == Region::Asia && region("Bali") == Region::Asia && region("Džakarta") == Region::Asia);
    CHECK(region("Sidnej") == Region::Australia && region("Pert") == Region::Australia && region("Okland") == Region::Australia);
    CHECK(region("Istanbul") == Region::Europe && region("Reykjavik") == Region::Europe && region("Larnaka") == Region::Europe);
    size_t onMap = 0;
    for (const Place& place : catalog.places())
        if (!place.isAirport && regionOf(place.lat, place.lon) == Region::Europe)
            ++onMap;
    CHECK(onMap >= 126);
    CHECK(catalog.find("SJJ") && !catalog.find("Nepostojeci grad") && !catalog.find(""));
}

static void testCsv()
{
    PlanData data;
    City city; city.id = 1; city.name = "Beč";
    data.cities = { city };
    Transport t = option(1, 1, Direction::Return, "Beč; \"VIE\"", "Sarajevo", td::Date(2027, 4, 12), 9550, 200);
    t.kind = TransportKind::Train; t.note = "čž";
    data.transports = { t };
    std::stringstream file;
    csv::writeTransports(file, data);
    const auto back = csv::readTransports(file);
    CHECK(back.rows.size() == 1 && back.badLines.empty());
    if (back.rows.size() == 1)
    {
        const Transport& r = back.rows[0].transport;
        CHECK(str(back.rows[0].cityName) == "Beč" && str(r.origin) == str(t.origin) && r.price == 9550 && r.extra == 200);
        CHECK(r.kind == t.kind && r.direction == t.direction && r.date == t.date && str(r.note) == "čž");
    }
    std::stringstream bad("city;direction\nRim;outbound;plane;A;B;2027-13-01;10;0\nRim;outbound;plane;A;B;2027-12-01;10;0;x\n");
    const auto mixed = csv::readTransports(bad);
    CHECK(mixed.rows.size() == 1 && mixed.badLines == std::vector<int>{ 2 });
}

static void testDatabase(const std::string& dataDir)
{
    const fs::path file = fs::temp_directory_path() / "flightplanner_test.db";
    fs::copy_file(fs::path(dataDir) / "empty.db", file, fs::copy_options::overwrite_existing);
    Database db;
    CHECK(!db.open((dataDir + "/places.csv").c_str()));     // nije baza
    CHECK(db.open(file.string().c_str()));

    City city; city.name = "Beč"; city.country = "AT"; city.nightPrice = 7050; city.lat = 48.2; city.lon = 16.37; city.hasPosition = true;
    CHECK(db.save(city) && city.id == 1);
    Transport out = option(0, city.id, Direction::Outbound, "Sarajevo SJJ", "Beč VIE", td::Date(2027, 4, 9), 8900, 150);
    Transport back = option(0, city.id, Direction::Return, "Beč VIE", "Sarajevo SJJ", td::Date(2027, 4, 12), 9500);
    back.kind = TransportKind::Bus;
    CHECK(db.save(out) && db.save(back) && back.id == 2);
    Stay stay; stay.cityID = city.id; stay.name = "Hotel 'Kod Đure'"; stay.nightPrice = 6100;
    CHECK(db.save(stay));
    Transfer tr; tr.cityID = city.id; tr.stayID = stay.id; tr.line = "559"; tr.price = 1000; tr.travelMinutes = 35;
    tr.waitMinutes = 10; tr.vehicles = 2; tr.kind = TransferKind::Metro; tr.use = TransferUse::Departure;
    CHECK(db.save(tr));
    const Favorite favorite{ out.id, back.id, stay.id };
    CHECK(db.setFavorite(favorite, true) && db.setFavorite(favorite, true));

    PlanData data;
    CHECK(db.open(file.string().c_str()) && db.load(data));     // ponovno otvaranje
    CHECK(data.cities.size() == 1 && str(data.cities[0].name) == "Beč" && data.cities[0].nightPrice == 7050);
    CHECK(std::fabs(data.cities[0].lon - 16.37) < 1e-9 && data.cities[0].hasPosition);
    CHECK(data.transports.size() == 2 && data.transports[0].date == out.date && data.transports[1].kind == TransportKind::Bus);
    CHECK(data.transports[0].extra == 150 && str(data.transports[0].destination) == "Beč VIE");
    CHECK(data.stays.size() == 1 && str(data.stays[0].name) == "Hotel 'Kod Đure'");
    CHECK(data.transfers.size() == 1 && str(data.transfers[0].line) == "559" && data.transfers[0].vehicles == 2);
    CHECK(data.transfers[0].kind == TransferKind::Metro && data.transfers[0].use == TransferUse::Departure);
    CHECK(data.favorites.size() == 1 && data.favorites[0] == favorite);

    out.price = 7700;
    CHECK(db.save(out) && db.load(data) && data.transports.size() == 2 && data.transports[0].price == 7700);
    CHECK(!db.open((dataDir + "/places.csv").c_str()) && db.load(data) && data.cities.size() == 1);  // stara baza ostaje
    CHECK(db.removeStay(stay.id) && db.load(data) && data.transfers.empty() && data.favorites.empty());
    CHECK(db.setFavorite(Favorite{ out.id, back.id, 0 }, true));
    CHECK(db.removeCity(city.id) && db.load(data));
    CHECK(data.cities.empty() && data.transports.empty() && data.favorites.empty());

    fs::copy_file(fs::path(dataDir) / "example.db", file, fs::copy_options::overwrite_existing);
    CHECK(db.open(file.string().c_str()) && db.load(data) && data.cities.size() == 6);
    const auto trips = TripPlanner::plan(data, TripFilter());
    CHECK(trips.size() == 14);
    if (!trips.empty())
        std::cout << "Primjer: najjeftinije " << trips[0].city.name.c_str() << ", " << fmt::money(trips[0].total).c_str() << "\n";
}

// Plan koji prodje kroz kod mora ostati isti
static void testShareCode(const std::string& dataDir)
{
    const fs::path file = fs::temp_directory_path() / "flightplanner_share.db";
    fs::copy_file(fs::path(dataDir) / "example.db", file, fs::copy_options::overwrite_existing);
    Database db;
    SharedPlan plan, copy;
    plan.name = "Ljeto čćžšđ";
    CHECK(db.open(file.string().c_str()) && db.load(plan.data));
    const std::string code = share::encode(plan);
    std::cout << "Kod cijelog primjera: " << code.size() << " znakova\n";
    CHECK(share::decode("Gle, ovo mi je plan: " + code + "\nJavi se!", copy));
    CHECK(copy.name == plan.name && share::encode(copy) == code);
    CHECK(copy.data.cities.size() == plan.data.cities.size() && copy.data.favorites.size() == plan.data.favorites.size());
    const auto before = TripPlanner::plan(plan.data, TripFilter()), after = TripPlanner::plan(copy.data, TripFilter());
    CHECK(before.size() == after.size() && !after.empty() && before[0].total == after[0].total &&
          before[0].outbound.date == after[0].outbound.date && before[0].stay.name == after[0].stay.name);

    // Odsjecen ili izmijenjen kod se odbija, a postojeci plan ostaje netaknut
    CHECK(!share::decode("", copy) && !share::decode("PLAN1-", copy) && !share::decode("obicna poruka", copy));
    CHECK(!share::decode(code.substr(0, code.size() / 2), copy));
    std::string damaged = code;
    damaged[code.size() / 2] = damaged[code.size() / 2] == 'A' ? 'B' : 'A';
    CHECK(!share::decode(damaged, copy) && copy.data.cities.size() == plan.data.cities.size());

    SharedPlan onlyCity;
    onlyCity.name = "Zagreb";
    onlyCity.data.cities = { plan.data.cities[0] };
    CHECK(share::decode(share::encode(onlyCity), copy) && copy.data.transports.empty());
}

int main(int argc, const char** argv)
{
    const std::string dataDir = argc > 1 ? argv[1] : "res/data";
    testFormat();
    testPlanner();
    testStatus();
    testCatalog(dataDir);
    testCsv();
    testDatabase(dataDir);
    testShareCode(dataDir);
    std::cout << "Proslo: " << nPassed << ", palo: " << nFailed << "\n";
    return nFailed == 0 ? 0 : 1;
}
