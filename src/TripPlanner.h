//
//  Spajanje polazaka, povrataka, smjestaja i lokalnog prevoza u putovanja.
//
#pragma once
#include "Model.h"

enum class TripSort : int { Cost = 0, LongestStay, ShortestStay, LeastWaiting, FewestVehicles };
enum class TransferSort : int { Price = 0, Waiting, Vehicles };

constexpr int cTripSorts = 5;
constexpr int cTransferSorts = 3;

struct TripFilter
{
    td::INT4 cityID = 0;            // 0 = svi gradovi
    bool useEarliest = false;
    td::Date earliest;              // najraniji polazak
    bool useLatest = false;
    td::Date latest;                // najkasniji povratak
    int minNights = 0;
    int maxNights = 365;
    Cents maxCost = 0;              // 0 = bez ogranicenja
    bool allStays = false;          // false = samo najjeftiniji smjestaj u gradu
    bool useTransfers = true;       // uracunaj lokalni prevoz
    TransferSort transferFirst = TransferSort::Price;
    TransferSort transferSecond = TransferSort::Waiting;
    TripSort sortBy = TripSort::Cost;
};

// Jedan prijedlog putovanja sa obracunom. Sadrzi kopije podataka, pa ostaje ispravan
// i kad se plan u medjuvremenu promijeni.
struct Trip
{
    City city;
    Transport outbound;
    Transport inbound;
    Stay stay;                      // stay.id == 0: okvirna cijena grada
    bool hasStayPrice = false;      // false = za grad nema nikakve cijene nocenja
    bool hasArrival = false;
    bool hasDeparture = false;
    Transfer arrival;               // stanica -> smjestaj
    Transfer departure;             // smjestaj -> stanica

    int nights = 0;
    Cents tickets = 0;
    Cents extras = 0;
    Cents lodging = 0;
    Cents transfers = 0;
    Cents total = 0;
    int waitMinutes = 0;
    int vehicles = 0;

    Favorite key() const { return Favorite{ outbound.id, inbound.id, stay.id }; }
};

// Koliko je podataka uneseno za jedan grad
struct CityStatus
{
    int outbounds = 0;
    int returns = 0;
    int combinations = 0;           // parovi u kojima povratak nije prije polaska
    bool hasNightPrice = false;
};

// Sta korisnik treba sljedece uraditi
enum class NextStep : int { AddCity = 0, AddTransport, CompareTrips };

class TripPlanner
{
public:
    static std::vector<Trip> plan(const PlanData& data, const TripFilter& filter);
    static CityStatus cityStatus(const PlanData& data, const City& city);
    static NextStep nextStep(const PlanData& data);

    // Najbolji transfer za dolazak (forArrival) ili odlazak, ili nullptr ako nijedan ne odgovara
    static const Transfer* bestTransfer(const PlanData& data, td::INT4 cityID, td::INT4 stayID,
                                        const td::String& station, bool forArrival,
                                        TransferSort first, TransferSort second);
    static bool transferLess(const Transfer& a, const Transfer& b, TransferSort first, TransferSort second);
    static void sort(std::vector<Trip>& trips, TripSort sortBy);
};
