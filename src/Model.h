//
//  Podaci s kojima radi aplikacija. Bez GUI-a i bez baze, da se mogu testirati odvojeno.
//
#pragma once
#include <td/Date.h>
#include <td/String.h>
#include <vector>

// Novac se cuva kao cijeli broj centi (INTEGER u bazi), pa nema gresaka zaokruzivanja.
using Cents = td::INT4;
// Najveci pojedinacni iznos (20.000 EUR): ni godinu dana nocenja ne prelazi opseg INT4
constexpr Cents cMaxAmount = 2000000;

enum class Direction : td::INT4 { Outbound = 0, Return };
enum class TransportKind : td::INT4 { Plane = 0, Bus, Train, Ship, Other };
enum class TransferKind : td::INT4 { Bus = 0, Metro, Tram, Train, Taxi, Walk, Other };
enum class TransferUse : td::INT4 { Both = 0, Arrival, Departure };

constexpr int cTransportKinds = 5;
constexpr int cTransferKinds = 7;
constexpr int cTransferUses = 3;

// Grad koji korisnik razmatra
struct City
{
    td::INT4 id = 0;
    td::String name;
    td::String country;
    Cents nightPrice = 0;       // okvirna cijena nocenja, 0 = nije unesena
    double lat = 0;
    double lon = 0;
    bool hasPosition = false;   // bez koordinata grad se ne crta na karti
    td::String note;
};

// Jedna polazna ili povratna opcija prevoza
struct Transport
{
    td::INT4 id = 0;
    td::INT4 cityID = 0;
    Direction direction = Direction::Outbound;
    TransportKind kind = TransportKind::Plane;
    td::String origin;
    td::String destination;
    td::Date date;
    Cents price = 0;
    Cents extra = 0;            // prtljag, sjediste, rezervacija...
    td::String note;

    Cents total() const { return price + extra; }
};

// Opcija prevoza iz CSV-a: grad je zadan nazivom, jer ID zavisi od plana
struct ImportedTransport
{
    td::String cityName;
    Transport transport;
};

// Konkretan smjestaj u gradu (napredni unos)
struct Stay
{
    td::INT4 id = 0;
    td::INT4 cityID = 0;
    td::String name;
    Cents nightPrice = 0;
    td::String note;
};

// Lokalni prevoz izmedju stanice/aerodroma i smjestaja, npr. autobus 559
struct Transfer
{
    td::INT4 id = 0;
    td::INT4 cityID = 0;
    td::INT4 stayID = 0;        // 0 = vrijedi za bilo koji smjestaj u gradu
    TransferUse use = TransferUse::Both;
    TransferKind kind = TransferKind::Bus;
    td::String station;         // prazno = vrijedi za svaku stanicu
    td::String line;            // "559" ili "559 + U7"
    Cents price = 0;
    td::INT4 travelMinutes = 0;
    td::INT4 waitMinutes = 0;   // ukupno cekanje, ukljucujuci presjedanja
    td::INT4 vehicles = 1;      // broj prevoznih sredstava
    td::String note;

    td::INT4 totalMinutes() const { return travelMinutes + waitMinutes; }
};

// Putovanje oznaceno kao omiljeno
struct Favorite
{
    td::INT4 outboundID = 0;
    td::INT4 returnID = 0;
    td::INT4 stayID = 0;

    bool operator==(const Favorite& f) const
    {
        return outboundID == f.outboundID && returnID == f.returnID && stayID == f.stayID;
    }
};

// Cijeli plan, onako kako je zapisan u bazi
struct PlanData
{
    std::vector<City> cities;
    std::vector<Transport> transports;
    std::vector<Stay> stays;
    std::vector<Transfer> transfers;
    std::vector<Favorite> favorites;
};

// Vraca element s trazenim ID-em ili nullptr
template <typename T>
const T* findByID(const std::vector<T>& items, td::INT4 id)
{
    for (const auto& item : items)
        if (item.id == id)
            return &item;
    return nullptr;
}
