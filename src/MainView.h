//
//  Traka s ikonama lijevo i ekrani desno
//
#pragma once
#include "MenuIDs.h"
#include "ViewCalendar.h"
#include "ViewCities.h"
#include "ViewGuide.h"
#include "ViewMap.h"
#include "ViewStays.h"
#include "ViewTransfers.h"
#include "ViewTransports.h"
#include "ViewTrips.h"
#include "SideBar.h"
#include <gui/ViewSwitcher.h>

class Pages : public gui::ViewSwitcher
{
    ViewCities _cities;
    ViewTransports _transports;
    ViewStays _stays;
    ViewTransfers _transfers;
public:
    ViewTrips trips;
    ViewMap map;
private:
    ViewCalendar _calendar;
    ViewGuide _guide;
public:
    Pages(PlanStore& store, const ShowPage& showPage, const std::function<void()>& savePDF)
    : gui::ViewSwitcher(static_cast<size_t>(PageID::Count))
    , _cities(store, showPage)
    , _transports(store, showPage)
    , _stays(store)
    , _transfers(store)
    , trips(store, [showPage]() { showPage(PageID::Map); }, savePDF)
    , map(store)
    , _calendar(store)
    , _guide(showPage)
    {
        // Redoslijed odgovara nabrajanju PageID
        addView(&trips, true);
        addView(&_cities);
        addView(&_transports);
        addView(&_stays);
        addView(&_transfers);
        addView(&map);
        addView(&_calendar);
        addView(&_guide);
    }
};

class MainView : public gui::View
{
    SideBar _sideBar;
    Pages _pages;
    gui::HorizontalLayout _hl;
public:
    MainView(PlanStore& store, const std::function<void()>& savePDF)
    : _sideBar([this](PageID page) { _pages.showView(static_cast<int>(page)); })
    , _pages(store, [this](PageID page) { showPage(page); }, savePDF)
    , _hl(2)
    {
        setMargins(0, 0, 0, 0);
        _hl << _sideBar << _pages;
        setLayout(&_hl);
    }

    void showPage(PageID page)
    {
        _sideBar.select(page);
        _pages.showView(static_cast<int>(page));
    }

    void applyFilter() { _pages.trips.applyFilter(); }
    bool saveTripPDF(const td::String& fileName) { return _pages.trips.savePDF(fileName); }
    bool saveMapPDF(const td::String& fileName) { return _pages.map.savePDF(fileName); }
};
