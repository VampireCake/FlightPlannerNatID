//
//  Pretraga: filteri, rangirani prijedlozi i kartica izabranog putovanja
//
#pragma once
#include "Page.h"
#include <gui/Application.h>
#include <gui/Canvas.h>
#include <gui/SplitterLayout.h>

// Canvas s karticom putovanja
class TripCanvas : public gui::Canvas
{
    TripPainter _painter;
    gui::Size _size = { 0, 0 };
    bool _exporting = false;

    void onResize(const gui::Size& newSize) override { _size = newSize; }
    void onDraw(const gui::Rect&) override
    {
        // PDF je uvijek svijetao i velicine A4 (72 tacke po incu)
        if (_exporting)
            _painter.draw(pageSize(), false);
        else
            _painter.draw(_size, gui::Application::isDarkMode());
    }
    static gui::Size pageSize() { return gui::Size(595, 842); }
public:
    TripCanvas()
    {
        enableResizeEvent(true);
        setSizeLimits(400, gui::Control::Limit::UseAsMin, 420, gui::Control::Limit::UseAsMin);
    }

    void setTrip(const Trip* pTrip, NextStep nextStep)
    {
        _painter.setTrip(pTrip);
        _painter.setNextStep(nextStep);
        reDraw();
    }

    bool saveToPDF(const td::String& fileName)
    {
        if (!_painter.hasTrip())
            return false;
        _exporting = true;
        const gui::Size page = pageSize();
        const bool ok = exportToPDF(gui::Rect(0, 0, page.width, page.height), fileName);
        _exporting = false;
        reDraw();
        return ok;
    }
};

// Lijeva strana: filteri i tabela
class TripSearch : public Page
{
    gui::Label _lblCity, _lblEarliest, _lblLatest, _lblMin, _lblMax, _lblCost, _lblSort, _lblTransfer, _lblThen;
    CityCombo _city;
    gui::DateEdit _earliest, _latest;
    gui::NumericEdit _minNights, _maxNights, _maxCost;
    gui::ComboBox _sort, _transferFirst, _transferSecond;
    gui::CheckBox _useDates, _allStays, _useTransfers, _favorites;
    gui::Button _btnSearch;
    gui::HorizontalLayout _hlChecks, _hlButtons;
    TextTable _table;
    gui::GridLayout _gl;

    void search()
    {
        TripFilter f;
        f.cityID = _city.selectedID();
        f.useEarliest = f.useLatest = _useDates.isChecked();
        f.earliest = _earliest.getValue();
        f.latest = _latest.getValue();
        f.minNights = getInt(_minNights);
        f.maxNights = getInt(_maxNights);
        f.maxCost = getCents(_maxCost);
        f.sortBy = static_cast<TripSort>(_sort.getSelectedIndex());
        f.allStays = _allStays.isChecked();
        f.useTransfers = _useTransfers.isChecked();
        f.transferFirst = static_cast<TransferSort>(_transferFirst.getSelectedIndex());
        f.transferSecond = static_cast<TransferSort>(_transferSecond.getSelectedIndex());
        if (f.minNights > f.maxNights)
            return showError(tr("errNights"));
        if (f.useEarliest && (!fmt::isSet(f.earliest) || !fmt::isSet(f.latest) || f.latest < f.earliest))
            return showError(tr("errDateRange"));

        auto properties = getAppProperties();
        properties->setValue("tripSort", _sort.getSelectedIndex());
        properties->setValue("transferFirst", _transferFirst.getSelectedIndex());
        properties->setValue("transferSecond", _transferSecond.getSelectedIndex());
        _store.setFilter(f, _favorites.isChecked());
    }

    void refresh()
    {
        std::vector<TextTable::Row> rows;
        const auto& trips = _store.trips();
        for (size_t i = 0; i < trips.size(); ++i)
        {
            const Trip& t = trips[i];
            td::String rank;
            rank.format("%d.", static_cast<int>(i) + 1);
            if (_store.isFavorite(t))
                rank += " \xE2\x98\x85";
            rows.push_back({ static_cast<td::INT4>(i), { rank, t.city.name, fmt::date(t.outbound.date), fmt::date(t.inbound.date),
                             number(t.nights), fmt::money(t.total),
                             draw::join(TripPainter::kindName(t.outbound.kind), " / ", TripPainter::kindName(t.inbound.kind)),
                             TripPainter::stayName(t), fmt::minutes(t.waitMinutes), number(t.vehicles) } });
        }
        _table.fill(rows);
        if (trips.empty())
            showError(tr(_favorites.isChecked() ? "noFavorites" : "noTrips"));
        else
        {
            td::String text = tr("foundTrips");
            text += " ";
            text += number(static_cast<int>(trips.size()));
            showInfo(text);
        }
    }
public:
    TripSearch(PlanStore& store)
    : Page(store)
    , _lblCity(tr("city"))
    , _lblEarliest(tr("earliest"))
    , _lblLatest(tr("latest"))
    , _lblMin(tr("minNights"))
    , _lblMax(tr("maxNights"))
    , _lblCost(tr("maxCost"))
    , _lblSort(tr("sortBy"))
    , _lblTransfer(tr("transferBy"))
    , _lblThen(tr("sortSecond"))
    , _minNights(td::int4)
    , _maxNights(td::int4)
    , _maxCost(td::decimal2)
    , _useDates(tr("useDates"))
    , _allStays(tr("allStays"))
    , _useTransfers(tr("useTransfers"))
    , _favorites(tr("onlyFavorites"))
    , _btnSearch(tr("btnSearch"), tr("btnSearchTT"))
    , _hlChecks(6)
    , _hlButtons(2)
    , _table({ { "#", 50 }, { gui::tr("city"), 95 }, { gui::tr("outbound"), 90 }, { gui::tr("return"), 90 }, { gui::tr("nights"), 65, true },
               { gui::tr("total"), 110, true }, { gui::tr("transport"), 125 }, { gui::tr("stay"), 150 },
               { gui::tr("waiting"), 80, true }, { gui::tr("colVehicles"), 80, true } })
    , _gl(8, 4)
    {
        fillCombo(_sort, { "sortCost", "sortLongest", "sortShortest", "sortWaiting", "sortVehicles" });
        fillCombo(_transferFirst, { "price", "waiting", "colVehicles" });
        fillCombo(_transferSecond, { "price", "waiting", "colVehicles" });
        auto properties = getAppProperties();
        _sort.selectIndex(std::clamp(properties->getValue("tripSort", 0), 0, cTripSorts - 1), false);
        _transferFirst.selectIndex(std::clamp(properties->getValue("transferFirst", 0), 0, cTransferSorts - 1), false);
        _transferSecond.selectIndex(std::clamp(properties->getValue("transferSecond", 1), 0, cTransferSorts - 1), false);

        for (gui::NumericEdit* edit : { &_minNights, &_maxNights })
        {
            edit->setMinValue(0);
            edit->setMaxValue(365);
        }
        limitMoney(_maxCost);
        _maxCost.setToolTip(tr("maxCostTT"));
        _minNights.setValue(td::INT4(1));
        _maxNights.setValue(td::INT4(14));
        setCents(_maxCost, 0);
        td::Date today(true);
        _earliest.setValue(today);
        _latest.setValue(today + 180);
        _useDates.setChecked(false, false);
        _allStays.setChecked(false, false);
        _useTransfers.setChecked(true, false);
        _favorites.setChecked(false, false);

        // Izbori se primjenjuju odmah, a kucane vrijednosti na dugme "Pretrazi"
        _city.onUserSelection([this]() { search(); });
        _sort.onChangedSelection([this]() { search(); });
        _transferFirst.onChangedSelection([this]() { search(); });
        _transferSecond.onChangedSelection([this]() { search(); });
        for (gui::CheckBox* box : { &_useDates, &_allStays, &_useTransfers, &_favorites })
            box->onClick([this]() { search(); });
        _btnSearch.setAsDefault();
        _btnSearch.onClick([this]() { search(); });
        _table.onSelectedID([this](td::INT4 index) { _store.selectTrip(index); });

        _hlChecks << _useDates << _allStays << _useTransfers << _favorites;
        _hlChecks.appendSpacer();
        _hlButtons << _btnSearch;
        _hlButtons.appendSpacer();

        gui::GridComposer gc(_gl);
        gc.appendRow(_lblCity) << _city << _lblSort << _sort;
        gc.appendRow(_lblEarliest) << _earliest << _lblLatest << _latest;
        gc.appendRow(_lblMin) << _minNights << _lblMax << _maxNights;
        gc.appendRow(_lblTransfer) << _transferFirst << _lblThen << _transferSecond;
        gc.appendRow(_lblCost) << _maxCost;
        gc.appendCol(_hlButtons, 0);
        gc.appendRow(_hlChecks, 0);
        gc.appendRow(_hlStatus, 0);
        gc.appendRow(_table, 0);
        setLayout(&_gl);

        _store.addListener([this](PlanStore::Change change)
        {
            if (change == PlanStore::Change::Plan)
                _city.fill({}, tr("allCities"));
            else if (change == PlanStore::Change::Data)
                _city.fill(_store.data().cities, tr("allCities"));
            else if (change == PlanStore::Change::Trips)
                refresh();
            else
                _table.selectID(_store.selectedIndex());
        });
    }

    void applyFilter() { search(); }
};

// Desna strana: radnje nad izabranim putovanjem i njegova kartica
class TripPanel : public gui::View
{
    gui::Button _btnFavorite, _btnMap, _btnPDF;
    gui::HorizontalLayout _hl;
    TripCanvas _card;
    gui::GridLayout _gl;
public:
    TripPanel(PlanStore& store, const std::function<void()>& showMap, const std::function<void()>& savePDF)
    : _btnFavorite(tr("btnFavorite"), tr("btnFavoriteTT"))
    , _btnMap(tr("btnMap"), tr("btnMapTT"))
    , _btnPDF(tr("btnPDF"), tr("btnPDFTT"))
    , _hl(4)
    , _gl(2, 1)
    {
        // Sirina dugmadi odredjuje i pocetnu sirinu kartice
        for (gui::Button* btn : { &_btnFavorite, &_btnMap, &_btnPDF })
            btn->setSizeLimits(150, gui::Control::Limit::UseAsMin);
        _btnFavorite.onClick([&store]() { store.toggleFavorite(); });
        _btnMap.onClick(showMap);
        _btnPDF.onClick(savePDF);
        _hl << _btnFavorite << _btnMap << _btnPDF;
        _hl.appendSpacer();
        gui::GridComposer gc(_gl);
        gc.appendRow(_hl);
        gc.appendRow(_card);
        setLayout(&_gl);
        store.addListener([this, &store](PlanStore::Change change)
        {
            if (change != PlanStore::Change::Selection)
                return;
            const Trip* trip = store.selectedTrip();
            _card.setTrip(trip, store.nextStep());
            for (gui::Button* btn : { &_btnFavorite, &_btnMap, &_btnPDF })
                btn->enable(trip != nullptr);
            _btnFavorite.setTitle(tr(trip && store.isFavorite(*trip) ? "btnUnfavorite" : "btnFavorite"));
        });
    }

    bool savePDF(const td::String& fileName) { return _card.saveToPDF(fileName); }
};

class ViewTrips : public gui::View
{
    TripSearch _search;
    TripPanel _panel;
    gui::SplitterLayout _splitter;
public:
    ViewTrips(PlanStore& store, const std::function<void()>& showMap, const std::function<void()>& savePDF)
    : _search(store)
    , _panel(store, showMap, savePDF)
    , _splitter(gui::SplitterLayout::Orientation::Horizontal, gui::SplitterLayout::AuxiliaryCell::Second)
    {
        setMargins(0, 0, 0, 0);
        _splitter.setToolTipForMinimizedAux(tr("tripCard"));
        _splitter.setContent(_search, _panel);
        setLayout(&_splitter);
    }

    void applyFilter() { _search.applyFilter(); }
    bool savePDF(const td::String& fileName) { return _panel.savePDF(fileName); }
};
