//
//  Kartica putovanja: vremenska linija puta i struktura troska. Ista se crta na ekranu i u PDF-u.
//
#pragma once
#include "Drawing.h"
#include "TripPlanner.h"

class TripPainter
{
public:
    struct Step                 // jedan korak na vremenskoj liniji
    {
        Mark mark = Mark::Outbound;
        td::String date;
        td::String title;
        td::String details;
        Cents cost;
        bool showCost;
    };
private:
    std::vector<Step> _steps;
    Trip _trip;
    bool _hasTrip = false;
    NextStep _nextStep = NextStep::CompareTrips;

    void addTransport(const Transport& t);
    void addTransfer(bool exists, const Transfer& t, const td::String& station, const td::String& stay, bool isArrival);
    double drawHeader(double width, double margin, const Palette& palette) const;
    double drawSteps(double width, double height, double top, double margin, const Palette& palette) const;
    void drawCosts(double width, double top, double margin, const Palette& palette) const;
    void drawGuide(double width, double margin, const Palette& palette) const;
public:
    void setTrip(const Trip* pTrip);
    // Dok nema nijednog putovanja, umjesto kartice se crtaju koraci do prvog prijedloga
    void setNextStep(NextStep step) { _nextStep = step; }
    bool hasTrip() const { return _hasTrip; }
    const Trip& getTrip() const { return _trip; }
    // Koraci redom kojim se desavaju: polazak, lokalni prevoz, boravak, lokalni prevoz, povratak
    const std::vector<Step>& steps() const { return _steps; }
    void draw(const gui::Size& size, bool darkMode) const;

    static td::String kindName(TransportKind kind);
    static td::String kindName(TransferKind kind);
    static td::String stayName(const Trip& trip);
};
