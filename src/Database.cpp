#include "Database.h"
#include "Format.h"

namespace
{
    constexpr td::INT4 cPlanVersion = 1;
    constexpr int cTextLen = 200;       // najveca duzina teksta u bajtima

    // Tekstualni parametar naredbe
    class TextParam
    {
        td::Variant _value;
    public:
        TextParam(const td::String& text)
        : _value(td::string8, td::nch, cTextLen)
        {
            _value.setValue(fmt::clip(text, cTextLen));
        }
        td::Variant& value() { return _value; }
    };
}

bool Database::failed(dp::IStatementPtr& stat)
{
    stat->getErrorStr(_error);
    return false;
}

bool Database::open(const td::String& fileName)
{
    dp::IDatabase* pDB = dp::create(dp::IDatabase::ConnType::CT_SQLITE, dp::IDatabase::ServerType::SER_SQLITE3);
    if (!pDB)
        return false;
    if (!pDB->connect(fileName))
    {
        pDB->getErrorStr(_error);
        pDB->release();
        return false;
    }

    bool isPlan = false;
    {
        // Naredba se mora osloboditi prije baze, zato je u posebnom bloku
        dp::IStatementPtr stat(pDB->createStatement("SELECT version FROM plan_info"));
        if (stat.ptr())
        {
            td::INT4 version = 0;
            dp::Columns cols(stat->allocBindColumns(1));
            cols << "version" << version;
            isPlan = stat->execute() && stat->moveNext() && version == cPlanVersion;
            if (!isPlan)
                stat->getErrorStr(_error);
        }
    }
    if (!isPlan)
    {
        pDB->release();
        return false;
    }
    _db = pDB;      // operator= prvo oslobadja staru bazu
    return true;
}

bool Database::load(PlanData& data)
{
    if (!_db)
        return false;
    PlanData loaded;
    if (!loadCities(loaded.cities) || !loadTransports(loaded.transports) || !loadStays(loaded.stays) ||
        !loadTransfers(loaded.transfers) || !loadFavorites(loaded.favorites))
        return false;
    data = loaded;
    return true;
}

bool Database::loadCities(std::vector<City>& cities)
{
    dp::IStatementPtr stat(_db->createStatement(
        "SELECT id, name, country, night_price, lat, lon, has_position, note FROM city ORDER BY name"));
    City city;
    td::INT4 hasPosition = 0;
    dp::Columns cols(stat->allocBindColumns(8));
    cols << "id" << city.id << "name" << city.name << "country" << city.country
         << "night_price" << city.nightPrice << "lat" << city.lat << "lon" << city.lon
         << "has_position" << hasPosition << "note" << city.note;
    if (!stat->execute())
        return failed(stat);
    while (stat->moveNext())
    {
        city.hasPosition = hasPosition != 0;
        cities.push_back(city);
    }
    return true;
}

bool Database::loadTransports(std::vector<Transport>& transports)
{
    dp::IStatementPtr stat(_db->createStatement(
        "SELECT id, city_id, direction, kind, origin, destination, travel_date, price, extra, note "
        "FROM transport ORDER BY city_id, direction, travel_date, id"));
    Transport t;
    td::INT4 direction = 0, kind = 0;
    td::String date;
    dp::Columns cols(stat->allocBindColumns(10));
    cols << "id" << t.id << "city_id" << t.cityID << "direction" << direction << "kind" << kind
         << "origin" << t.origin << "destination" << t.destination << "travel_date" << date
         << "price" << t.price << "extra" << t.extra << "note" << t.note;
    if (!stat->execute())
        return failed(stat);
    while (stat->moveNext())
    {
        if (!fmt::parseDate(date.c_str(), t.date))
            continue;
        t.direction = static_cast<Direction>(direction);
        t.kind = static_cast<TransportKind>(kind);
        transports.push_back(t);
    }
    return true;
}

bool Database::loadStays(std::vector<Stay>& stays)
{
    dp::IStatementPtr stat(_db->createStatement(
        "SELECT id, city_id, name, night_price, note FROM stay ORDER BY city_id, night_price, id"));
    Stay stay;
    dp::Columns cols(stat->allocBindColumns(5));
    cols << "id" << stay.id << "city_id" << stay.cityID << "name" << stay.name
         << "night_price" << stay.nightPrice << "note" << stay.note;
    if (!stat->execute())
        return failed(stat);
    while (stat->moveNext())
        stays.push_back(stay);
    return true;
}

bool Database::loadTransfers(std::vector<Transfer>& transfers)
{
    dp::IStatementPtr stat(_db->createStatement(
        "SELECT id, city_id, stay_id, use_for, kind, station, line, price, travel_minutes, wait_minutes, vehicles, note "
        "FROM transfer ORDER BY city_id, id"));
    Transfer t;
    td::INT4 use = 0, kind = 0;
    dp::Columns cols(stat->allocBindColumns(12));
    cols << "id" << t.id << "city_id" << t.cityID << "stay_id" << t.stayID << "use_for" << use << "kind" << kind
         << "station" << t.station << "line" << t.line << "price" << t.price << "travel_minutes" << t.travelMinutes
         << "wait_minutes" << t.waitMinutes << "vehicles" << t.vehicles << "note" << t.note;
    if (!stat->execute())
        return failed(stat);
    while (stat->moveNext())
    {
        t.use = static_cast<TransferUse>(use);
        t.kind = static_cast<TransferKind>(kind);
        transfers.push_back(t);
    }
    return true;
}

bool Database::loadFavorites(std::vector<Favorite>& favorites)
{
    dp::IStatementPtr stat(_db->createStatement("SELECT outbound_id, return_id, stay_id FROM favorite"));
    Favorite f;
    dp::Columns cols(stat->allocBindColumns(3));
    cols << "outbound_id" << f.outboundID << "return_id" << f.returnID << "stay_id" << f.stayID;
    if (!stat->execute())
        return failed(stat);
    while (stat->moveNext())
        favorites.push_back(f);
    return true;
}

td::INT4 Database::nextID(const char* sql)
{
    dp::IStatementPtr stat(_db->createStatement(sql));
    td::INT4 lastID = 0;
    dp::Columns cols(stat->allocBindColumns(1));
    cols << "id" << lastID;
    if (!stat->execute())
    {
        failed(stat);
        return 0;
    }
    return stat->moveNext() ? lastID + 1 : 1;       // prazna tabela: prvi zapis dobija ID 1
}

bool Database::run(dp::IStatementPtr& stat)
{
    dp::Transaction tr(_db);
    if (!stat->execute())
        return failed(stat);                        // destruktor transakcije vraca staro stanje
    if (tr.commit())
        return true;
    _db->getErrorStr(_error);
    return false;
}

// Redoslijed parametara je isti za INSERT i UPDATE: ID je uvijek posljednji.
// natID prazan tekst upisuje kao NULL, a kolone su NOT NULL, zato IFNULL(?,'') vraca prazan tekst.

bool Database::writeCity(const char* sql, const City& city)
{
    TextParam name(city.name), country(city.country), note(city.note);
    Cents price = city.nightPrice;
    double lat = city.lat, lon = city.lon;
    td::INT4 hasPosition = city.hasPosition ? 1 : 0, id = city.id;
    dp::IStatementPtr stat(_db->createStatement(sql));
    dp::Params par(stat->allocParams());
    par << name.value() << country.value() << price << lat << lon << hasPosition << note.value() << id;
    return run(stat);
}

bool Database::writeTransport(const char* sql, const Transport& t)
{
    TextParam origin(t.origin), destination(t.destination), date(td::String(fmt::isoDate(t.date).c_str())), note(t.note);
    td::INT4 cityID = t.cityID, id = t.id;
    td::INT4 direction = static_cast<td::INT4>(t.direction), kind = static_cast<td::INT4>(t.kind);
    Cents price = t.price, extra = t.extra;
    dp::IStatementPtr stat(_db->createStatement(sql));
    dp::Params par(stat->allocParams());
    par << cityID << direction << kind << origin.value() << destination.value() << date.value()
        << price << extra << note.value() << id;
    return run(stat);
}

bool Database::writeStay(const char* sql, const Stay& stay)
{
    TextParam name(stay.name), note(stay.note);
    td::INT4 cityID = stay.cityID, id = stay.id;
    Cents price = stay.nightPrice;
    dp::IStatementPtr stat(_db->createStatement(sql));
    dp::Params par(stat->allocParams());
    par << cityID << name.value() << price << note.value() << id;
    return run(stat);
}

bool Database::writeTransfer(const char* sql, const Transfer& t)
{
    TextParam station(t.station), line(t.line), note(t.note);
    td::INT4 cityID = t.cityID, stayID = t.stayID, id = t.id;
    td::INT4 use = static_cast<td::INT4>(t.use), kind = static_cast<td::INT4>(t.kind);
    td::INT4 travel = t.travelMinutes, wait = t.waitMinutes, vehicles = t.vehicles;
    Cents price = t.price;
    dp::IStatementPtr stat(_db->createStatement(sql));
    dp::Params par(stat->allocParams());
    par << cityID << stayID << use << kind << station.value() << line.value() << price
        << travel << wait << vehicles << note.value() << id;
    return run(stat);
}

bool Database::save(City& city)
{
    if (!_db)
        return false;
    if (city.id != 0)
        return writeCity("UPDATE city SET name=?, country=IFNULL(?,''), night_price=?, lat=?, lon=?, has_position=?, "
                         "note=IFNULL(?,'') WHERE id=?", city);
    city.id = nextID("SELECT id FROM city ORDER BY id DESC LIMIT 1");
    return city.id != 0 &&
        writeCity("INSERT INTO city (name, country, night_price, lat, lon, has_position, note, id) "
                  "VALUES (?,IFNULL(?,''),?,?,?,?,IFNULL(?,''),?)", city);
}

bool Database::save(Transport& transport)
{
    if (!_db)
        return false;
    if (transport.id != 0)
        return writeTransport("UPDATE transport SET city_id=?, direction=?, kind=?, origin=IFNULL(?,''), destination=IFNULL(?,''), travel_date=?, "
                              "price=?, extra=?, note=IFNULL(?,'') WHERE id=?", transport);
    transport.id = nextID("SELECT id FROM transport ORDER BY id DESC LIMIT 1");
    return transport.id != 0 &&
        writeTransport("INSERT INTO transport (city_id, direction, kind, origin, destination, travel_date, price, extra, note, id) "
                       "VALUES (?,?,?,IFNULL(?,''),IFNULL(?,''),?,?,?,IFNULL(?,''),?)", transport);
}

bool Database::save(Stay& stay)
{
    if (!_db)
        return false;
    if (stay.id != 0)
        return writeStay("UPDATE stay SET city_id=?, name=?, night_price=?, note=IFNULL(?,'') WHERE id=?", stay);
    stay.id = nextID("SELECT id FROM stay ORDER BY id DESC LIMIT 1");
    return stay.id != 0 &&
        writeStay("INSERT INTO stay (city_id, name, night_price, note, id) VALUES (?,?,?,IFNULL(?,''),?)", stay);
}

bool Database::save(Transfer& transfer)
{
    if (!_db)
        return false;
    if (transfer.id != 0)
        return writeTransfer("UPDATE transfer SET city_id=?, stay_id=?, use_for=?, kind=?, station=IFNULL(?,''), line=IFNULL(?,''), price=?, "
                             "travel_minutes=?, wait_minutes=?, vehicles=?, note=IFNULL(?,'') WHERE id=?", transfer);
    transfer.id = nextID("SELECT id FROM transfer ORDER BY id DESC LIMIT 1");
    return transfer.id != 0 &&
        writeTransfer("INSERT INTO transfer (city_id, stay_id, use_for, kind, station, line, price, travel_minutes, "
                      "wait_minutes, vehicles, note, id) VALUES (?,?,?,?,IFNULL(?,''),IFNULL(?,''),?,?,?,?,IFNULL(?,''),?)", transfer);
}

bool Database::executeWithID(const std::initializer_list<const char*>& statements, td::INT4 id)
{
    if (!_db)
        return false;
    dp::Transaction tr(_db);
    for (const char* sql : statements)
    {
        dp::IStatementPtr stat(_db->createStatement(sql));
        dp::Params par(stat->allocParams());
        par << id;
        if (!stat->execute())
            return failed(stat);        // destruktor transakcije vraca staro stanje
    }
    return tr.commit();
}

bool Database::removeCity(td::INT4 id)
{
    return executeWithID({
        "DELETE FROM favorite WHERE outbound_id IN (SELECT id FROM transport WHERE city_id=?)",
        "DELETE FROM transfer WHERE city_id=?",
        "DELETE FROM stay WHERE city_id=?",
        "DELETE FROM transport WHERE city_id=?",
        "DELETE FROM city WHERE id=?" }, id);
}

bool Database::removeTransport(td::INT4 id)
{
    return executeWithID({
        "DELETE FROM favorite WHERE outbound_id=?",
        "DELETE FROM favorite WHERE return_id=?",
        "DELETE FROM transport WHERE id=?" }, id);
}

bool Database::removeStay(td::INT4 id)
{
    return executeWithID({
        "DELETE FROM favorite WHERE stay_id=?",
        "DELETE FROM transfer WHERE stay_id=?",
        "DELETE FROM stay WHERE id=?" }, id);
}

bool Database::removeTransfer(td::INT4 id)
{
    return executeWithID({ "DELETE FROM transfer WHERE id=?" }, id);
}

bool Database::setFavorite(const Favorite& favorite, bool isFavorite)
{
    if (!_db)
        return false;
    Favorite f = favorite;
    dp::IStatementPtr stat(_db->createStatement(isFavorite
        ? "INSERT OR IGNORE INTO favorite (outbound_id, return_id, stay_id) VALUES (?,?,?)"
        : "DELETE FROM favorite WHERE outbound_id=? AND return_id=? AND stay_id=?"));
    dp::Params par(stat->allocParams());
    par << f.outboundID << f.returnID << f.stayID;
    return run(stat);
}
