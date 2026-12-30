//
//  Karta Evrope: lijevo prijedlozi, desno canvas s rutom izabranog putovanja
//
#pragma once
#include "MapPainter.h"
#include "Page.h"
#include <gui/Application.h>
#include <gui/Canvas.h>
#include <gui/SplitterLayout.h>
#include <td/Timer.h>

class MapCanvas : public gui::Canvas
{
    MapPainter _painter;
    gui::Size _size = { 0, 0 };
    gui::Point _lastPoint;
    bool _dragged = false;
    bool _sized = false;
    td::Timer<false> _timer;
    // Animacija zaustavljena usred crtanja se u natID-u vise ne moze pokrenuti, pa se gasi odmah poslije njega
    gui::AsyncFn _stopLater = [this]()
    {
        if (isAnimating())
            stopAnimation();
    };
    std::function<void(td::INT4)> _onCity;

    void onResize(const gui::Size& newSize) override
    {
        _size = newSize;
        if (_painter.setSize(newSize) && !_sized)
        {
            _sized = true;          // velicina je sad poznata, pa se ruta moze uklopiti
            _painter.showTrip();
        }
    }

    void onDraw(const gui::Rect&) override
    {
        if (isAnimating() && !_painter.setTime(_timer.getDurationInSeconds()))
            asyncCall(&_stopLater);
        _painter.draw(gui::Application::isDarkMode());
    }

    void onPrimaryButtonPressed(const gui::InputDevice& inputDevice) override
    {
        _lastPoint = inputDevice.getFramePoint();
        _dragged = false;
    }

    void onCursorDragged(const gui::InputDevice& inputDevice) override
    {
        const gui::Point pt = inputDevice.getFramePoint();
        const double dx = pt.x - _lastPoint.x, dy = pt.y - _lastPoint.y;
        if (!_dragged && dx * dx + dy * dy < 9)
            return;                 // sitno podrhtavanje misa nije pomjeranje
        _dragged = true;
        _lastPoint = pt;
        _painter.pan(dx, dy);
        reDraw();
    }

    void onPrimaryButtonReleased(const gui::InputDevice& inputDevice) override
    {
        if (_dragged || !_onCity)
            return;
        if (const auto* marker = _painter.markerAt(inputDevice.getFramePoint()))
            _onCity(marker->cityID);
    }

    bool onZoom(const gui::InputDevice& inputDevice) override
    {
        const double scale = inputDevice.getScale();
        if (scale > 0)
            zoomAt(scale, inputDevice.getFramePoint());
        return true;
    }

    bool onScroll(const gui::InputDevice& inputDevice) override
    {
        const double delta = inputDevice.getScrollDelta().y;
        if (delta != 0)
            zoomAt(delta > 0 ? 1.15 : 1 / 1.15, inputDevice.getFramePoint());
        return true;
    }

    void zoomAt(double factor, const gui::Point& pt)
    {
        _painter.zoom(factor, pt);
        reDraw();
    }
public:
    MapCanvas(const PlaceCatalog& catalog)
    : gui::Canvas({ gui::InputDevice::Event::PrimaryClicks, gui::InputDevice::Event::CursorDrag, gui::InputDevice::Event::Zoom })
    , _painter(catalog)
    {
        enableResizeEvent(true);
        registerForScrollEvents();
        setClipsToBounds();
        setPreferredFrameRateRange(30, 60);
        setSizeLimits(420, gui::Control::Limit::UseAsMin, 360, gui::Control::Limit::UseAsMin);
        _painter.load(gui::getResFileName(":europe"));
    }

    void onCityClicked(const std::function<void(td::INT4)>& fn) { _onCity = fn; }

    void setCities(const std::vector<City>& cities)
    {
        _painter.setCities(cities);
        reDraw();
    }

    // Vraca nazive mjesta koja nisu nadjena u katalogu
    td::String setTrip(const Trip* pTrip)
    {
        if (isAnimating())
            stopAnimation();
        _painter.setTrip(pTrip);
        _painter.showTrip();
        reDraw();
        return _painter.missingPlaces();
    }

    void zoomCenter(double factor) { zoomAt(factor, gui::Point(_size.width / 2, _size.height / 2)); }

    void showAll()
    {
        _painter.showAll();
        reDraw();
    }

    void showTrip()
    {
        _painter.showTrip();
        reDraw();
    }

    void animate()
    {
        if (!_painter.hasTrip() || isAnimating())
            return;
        _painter.setTime(0);
        _timer.start();
        startAnimation();
    }

    bool saveToPDF(const td::String& fileName) { return exportToPDF(fileName, true); }
};

// Lista prijedloga pored karte
class MapTripList : public Page
{
    gui::Label _title;
    TextTable _table;
    gui::GridLayout _gl;
public:
    MapTripList(PlanStore& store)
    : Page(store)
    , _title(tr("mapTrips"))
    , _table({ { gui::tr("city"), 95 }, { gui::tr("dates"), 105 }, { gui::tr("total"), 110, true } })
    , _gl(3, 1)
    {
        _title.setBold();
        _title.setSizeLimits(335, gui::Control::Limit::UseAsMin);     // da stanu sve kolone
        gui::GridComposer gc(_gl);
        gc.appendRow(_title);
        gc.appendRow(_hlStatus);
        gc.appendRow(_table);
        setLayout(&_gl);
        _table.onSelectedID([this](td::INT4 index) { _store.selectTrip(index); });
        _store.addListener([this](PlanStore::Change change)
        {
            if (change == PlanStore::Change::Trips)
            {
                std::vector<TextTable::Row> rows;
                const auto& trips = _store.trips();
                for (size_t i = 0; i < trips.size(); ++i)
                    rows.push_back({ static_cast<td::INT4>(i), { trips[i].city.name, draw::join(fmt::shortDate(trips[i].outbound.date),
                                     " - ", fmt::shortDate(trips[i].inbound.date)), fmt::money(trips[i].total) } });
                _table.fill(rows);
            }
            else if (change == PlanStore::Change::Selection)
                _table.selectID(_store.selectedIndex());
        });
    }

    void showMissing(const td::String& places)
    {
        if (places.isEmpty())
            clearStatus();
        else
            showError(draw::join(tr("mapMissing"), " ", places));
    }
};

// Canvas s dugmadima iznad
class MapPanel : public gui::View
{
    gui::Button _btnAll, _btnTrip, _btnIn, _btnOut, _btnAnimate;
    gui::HorizontalLayout _hl;
    gui::GridLayout _gl;
public:
    MapCanvas canvas;

    MapPanel(const PlaceCatalog& catalog)
    : _btnAll(tr("mapAll"))
    , _btnTrip(tr("mapTrip"))
    , _btnIn("+", tr("zoomIn"))
    , _btnOut("-", tr("zoomOut"))
    , _btnAnimate(tr("mapAnimate"), tr("mapAnimateTT"))
    , _hl(6)
    , _gl(2, 1)
    , canvas(catalog)
    {
        _hl << _btnAll << _btnTrip << _btnIn << _btnOut;
        _hl.appendSpacer();
        _hl << _btnAnimate;
        gui::GridComposer gc(_gl);
        gc.appendRow(_hl);
        gc.appendRow(canvas);
        setLayout(&_gl);
        _btnAll.onClick([this]() { canvas.showAll(); });
        _btnTrip.onClick([this]() { canvas.showTrip(); });
        _btnIn.onClick([this]() { canvas.zoomCenter(1.4); });
        _btnOut.onClick([this]() { canvas.zoomCenter(1 / 1.4); });
        _btnAnimate.onClick([this]() { canvas.animate(); });
    }
};

class ViewMap : public gui::View
{
    MapTripList _list;
    MapPanel _map;
    gui::SplitterLayout _splitter;
public:
    ViewMap(PlanStore& store)
    : _list(store)
    , _map(store.catalog())
    , _splitter(gui::SplitterLayout::Orientation::Horizontal, gui::SplitterLayout::AuxiliaryCell::First)
    {
        setMargins(0, 0, 0, 0);
        _splitter.setToolTipForMinimizedAux(tr("mapTrips"));
        _splitter.setContent(_list, _map);
        setLayout(&_splitter);
        _map.canvas.onCityClicked([&store](td::INT4 cityID) { store.selectCheapestForCity(cityID); });
        store.addListener([this, &store](PlanStore::Change change)
        {
            if (change == PlanStore::Change::Data)
                _map.canvas.setCities(store.data().cities);
            else if (change == PlanStore::Change::Selection)
                _list.showMissing(_map.canvas.setTrip(store.selectedTrip()));
        });
    }

    bool savePDF(const td::String& fileName) { return _map.canvas.saveToPDF(fileName); }
};
