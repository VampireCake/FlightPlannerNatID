#include "TripPlanner.h"
#include "Format.h"
#include <algorithm>

namespace
{
    int sortKey(const Transfer& t, TransferSort sortBy)
    {
        switch (sortBy)
        {
            case TransferSort::Waiting:  return t.waitMinutes;
            case TransferSort::Vehicles: return t.vehicles;
            default:                     return t.price;
        }
    }

    // Manja vrijednost znaci bolje mjesto na listi
    int sortKey(const Trip& t, TripSort sortBy)
    {
        switch (sortBy)
        {
            case TripSort::LongestStay:    return -t.nights;
            case TripSort::ShortestStay:   return t.nights;
            case TripSort::LeastWaiting:   return t.waitMinutes;
            case TripSort::FewestVehicles: return t.vehicles;
            default:                       return t.total;
        }
    }

    int nightsBetween(const Transport& out, const Transport& back)
    {
        return fmt::dayNumber(back.date) - fmt::dayNumber(out.date);
    }

    // Smjestaji koji ulaze u kombinacije za jedan grad
    std::vector<Stay> staysForCity(const PlanData& data, const City& city, bool allStays)
    {
        std::vector<Stay> stays;
        for (const auto& stay : data.stays)
            if (stay.cityID == city.id)
                stays.push_back(stay);

        if (stays.empty())
        {
            Stay estimate;              // nema konkretnog smjestaja: koristi se okvirna cijena
            estimate.cityID = city.id;
            estimate.nightPrice = city.nightPrice;
            stays.push_back(estimate);
        }
        else if (!allStays)
        {
            Stay cheapest = stays.front();
            for (const Stay& stay : stays)
                if (stay.nightPrice < cheapest.nightPrice)
                    cheapest = stay;
            stays.assign(1, cheapest);
        }
        return stays;
    }

    // Putovanje bez lokalnog prevoza, s izracunatim troskom
    Trip makeTrip(const City& city, const Transport& out, const Transport& back, const Stay& stay, int nights)
    {
        Trip trip;
        trip.city = city;
        trip.outbound = out;
        trip.inbound = back;
        trip.stay = stay;
        trip.hasStayPrice = stay.id != 0 || stay.nightPrice > 0;
        trip.nights = nights;
        trip.tickets = out.price + back.price;
        trip.extras = out.extra + back.extra;
        trip.lodging = stay.nightPrice * nights;
        trip.total = trip.tickets + trip.extras + trip.lodging;
        trip.vehicles = 2;                  // polazak i povratak
        return trip;
    }

    // Dodaje jednu voznju do smjestaja ili nazad u obracun
    void addTransfer(Trip& trip, const Transfer& transfer)
    {
        trip.transfers += transfer.price;
        trip.total += transfer.price;
        trip.waitMinutes += transfer.waitMinutes;
        trip.vehicles += transfer.vehicles;
    }

    void addTransfers(Trip& trip, const PlanData& data, const TripFilter& filter)
    {
        const Transfer* arrival = TripPlanner::bestTransfer(data, trip.city.id, trip.stay.id, trip.outbound.destination, true,
                                                            filter.transferFirst, filter.transferSecond);
        if (arrival)
        {
            trip.hasArrival = true;
            trip.arrival = *arrival;
            addTransfer(trip, *arrival);
        }
        const Transfer* departure = TripPlanner::bestTransfer(data, trip.city.id, trip.stay.id, trip.inbound.origin, false,
                                                              filter.transferFirst, filter.transferSecond);
        if (departure)
        {
            trip.hasDeparture = true;
            trip.departure = *departure;
            addTransfer(trip, *departure);
        }
    }
}

bool TripPlanner::transferLess(const Transfer& a, const Transfer& b, TransferSort first, TransferSort second)
{
    if (sortKey(a, first) != sortKey(b, first))
        return sortKey(a, first) < sortKey(b, first);
    if (sortKey(a, second) != sortKey(b, second))
        return sortKey(a, second) < sortKey(b, second);
    // Oba kriterija su ista: jeftiniji, pa brzi, pa prvi uneseni
    if (a.price != b.price)
        return a.price < b.price;
    if (a.totalMinutes() != b.totalMinutes())
        return a.totalMinutes() < b.totalMinutes();
    return a.id < b.id;
}

const Transfer* TripPlanner::bestTransfer(const PlanData& data, td::INT4 cityID, td::INT4 stayID,
                                          const td::String& station, bool forArrival,
                                          TransferSort first, TransferSort second)
{
    const TransferUse wrongUse = forArrival ? TransferUse::Departure : TransferUse::Arrival;
    const Transfer* best = nullptr;
    for (const auto& t : data.transfers)
    {
        if (t.cityID != cityID || t.use == wrongUse)
            continue;
        if (t.stayID != 0 && t.stayID != stayID)
            continue;
        if (!t.station.isEmpty() && !fmt::samePlace(t.station, station))
            continue;
        if (!best || transferLess(t, *best, first, second))
            best = &t;
    }
    return best;
}

std::vector<Trip> TripPlanner::plan(const PlanData& data, const TripFilter& filter)
{
    std::vector<Trip> trips;
    for (const City& city : data.cities)
    {
        if (filter.cityID != 0 && city.id != filter.cityID)
            continue;
        const std::vector<Stay> stays = staysForCity(data, city, filter.allStays);

        for (const Transport& out : data.transports)
        {
            if (out.cityID != city.id || out.direction != Direction::Outbound)
                continue;
            if (filter.useEarliest && out.date < filter.earliest)
                continue;

            for (const Transport& back : data.transports)
            {
                if (back.cityID != city.id || back.direction != Direction::Return)
                    continue;
                if (filter.useLatest && back.date > filter.latest)
                    continue;
                const int nights = nightsBetween(out, back);
                if (nights < 0 || nights < filter.minNights || nights > filter.maxNights)
                    continue;

                for (const Stay& stay : stays)
                {
                    Trip trip = makeTrip(city, out, back, stay, nights);
                    if (filter.useTransfers)
                        addTransfers(trip, data, filter);
                    if (filter.maxCost == 0 || trip.total <= filter.maxCost)
                        trips.push_back(trip);
                }
            }
        }
    }
    sort(trips, filter.sortBy);
    return trips;
}

CityStatus TripPlanner::cityStatus(const PlanData& data, const City& city)
{
    CityStatus status;
    status.hasNightPrice = city.nightPrice > 0;
    for (const Stay& stay : data.stays)
        if (stay.cityID == city.id)
            status.hasNightPrice = true;

    for (const Transport& out : data.transports)
    {
        if (out.cityID != city.id)
            continue;
        if (out.direction == Direction::Return)
        {
            ++status.returns;
            continue;
        }
        ++status.outbounds;
        for (const Transport& back : data.transports)
            if (back.cityID == city.id && back.direction == Direction::Return && nightsBetween(out, back) >= 0)
                ++status.combinations;
    }
    return status;
}

NextStep TripPlanner::nextStep(const PlanData& data)
{
    if (data.cities.empty())
        return NextStep::AddCity;
    for (const City& city : data.cities)
        if (cityStatus(data, city).combinations > 0)
            return NextStep::CompareTrips;
    return NextStep::AddTransport;
}

void TripPlanner::sort(std::vector<Trip>& trips, TripSort sortBy)
{
    // stable_sort: putovanja koja su po svemu ista zadrzavaju redoslijed
    std::stable_sort(trips.begin(), trips.end(), [sortBy](const Trip& a, const Trip& b)
    {
        if (sortKey(a, sortBy) != sortKey(b, sortBy))
            return sortKey(a, sortBy) < sortKey(b, sortBy);
        // Pri istoj vrijednosti prednost ima jeftinije, zatim duze, pa ranije putovanje
        if (a.total != b.total)
            return a.total < b.total;
        if (a.nights != b.nights)
            return a.nights > b.nights;
        return a.outbound.date < b.outbound.date;
    });
}
