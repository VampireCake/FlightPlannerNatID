//
//  Mjesecni kalendar: sve uneseni polasci i povratci, te trajanje izabranog putovanja.
//
#pragma once
#include "Drawing.h"
#include "TripPlanner.h"

class CalendarPainter
{
    int _year = 2027;
    int _month = 1;
    std::vector<Transport> _transports;
    std::vector<City> _cities;
    bool _hasTrip = false;
    int _tripFirst = 0, _tripLast = 0;      // redni brojevi dana
    td::INT4 _outboundID = 0, _returnID = 0;
    int _today = 0;
public:
    void setData(const PlanData& data);
    void setTrip(const Trip* pTrip);
    void setToday(const td::Date& today);
    void showMonth(int year, int month);
    void moveMonths(int delta);
    td::String title() const;               // "April 2027"
    // Datum na zadanoj tacki, prazan datum ako je tacka van mjeseca
    td::Date dateAt(const gui::Point& pt, const gui::Size& size) const;
    void draw(const gui::Size& size, bool darkMode) const;
};
