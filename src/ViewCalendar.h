//
//  Kalendar polazaka i povrataka
//
#pragma once
#include "CalendarPainter.h"
#include "Page.h"
#include <gui/Application.h>
#include <gui/Canvas.h>

class CalendarCanvas : public gui::Canvas
{
    gui::Size _size = { 0, 0 };
    std::function<void(const td::Date&)> _onDate;

    void onResize(const gui::Size& newSize) override { _size = newSize; }
    void onDraw(const gui::Rect&) override { painter.draw(_size, gui::Application::isDarkMode()); }
    void onPrimaryButtonPressed(const gui::InputDevice& inputDevice) override
    {
        const td::Date date = painter.dateAt(inputDevice.getFramePoint(), _size);
        if (_onDate && fmt::isSet(date))
            _onDate(date);
    }
public:
    CalendarPainter painter;

    CalendarCanvas()
    : gui::Canvas({ gui::InputDevice::Event::PrimaryClicks })
    {
        enableResizeEvent(true);
        setSizeLimits(560, gui::Control::Limit::UseAsMin, 420, gui::Control::Limit::UseAsMin);
        painter.setToday(td::Date(true));
    }
    void onDateClicked(const std::function<void(const td::Date&)>& fn) { _onDate = fn; }
};

class ViewCalendar : public Page
{
    gui::Label _title;
    gui::Button _btnPrevious, _btnNext, _btnToday, _btnTrip;
    gui::HorizontalLayout _hl;
    CalendarCanvas _canvas;
    gui::GridLayout _gl;

    void update()
    {
        _title.setTitle(_canvas.painter.title());
        _canvas.reDraw();
    }

    void showDate(const td::Date& date)
    {
        _canvas.painter.showMonth(date.getYear(), date.getMonth());
        update();
    }

    // Klik na dan ispisuje sve opcije tog dana
    void describe(const td::Date& date)
    {
        td::String text;
        for (const auto& t : _store.data().transports)
            if (t.date == date)
            {
                if (!text.isEmpty())
                    text += "  |  ";
                text += draw::join(t.origin, " \xE2\x86\x92 ", t.destination);
                text += " ";
                text += fmt::money(t.total());
            }
        showInfo(draw::join(fmt::date(date), ": ", text.isEmpty() ? tr("noTransports") : text));
    }
public:
    ViewCalendar(PlanStore& store)
    : Page(store)
    , _title(" ")
    , _btnPrevious("<", tr("previousMonth"))
    , _btnNext(">", tr("nextMonth"))
    , _btnToday(tr("today"))
    , _btnTrip(tr("selectedTrip"))
    , _hl(6)
    , _gl(3, 1)
    {
        _title.setBold();
        _title.setResizable();
        _hl << _btnPrevious << _btnNext << _title;
        _hl.appendSpacer();
        _hl << _btnTrip << _btnToday;
        gui::GridComposer gc(_gl);
        gc.appendRow(_hl);
        gc.appendRow(_hlStatus);
        gc.appendRow(_canvas);
        setLayout(&_gl);
        showDate(td::Date(true));

        _btnPrevious.onClick([this]() { _canvas.painter.moveMonths(-1); update(); });
        _btnNext.onClick([this]() { _canvas.painter.moveMonths(1); update(); });
        _btnToday.onClick([this]() { showDate(td::Date(true)); });
        _btnTrip.onClick([this]()
        {
            if (const Trip* trip = _store.selectedTrip())
                showDate(trip->outbound.date);
        });
        _canvas.onDateClicked([this](const td::Date& date) { describe(date); });
        _store.addListener([this](PlanStore::Change change)
        {
            if (change == PlanStore::Change::Data)
                _canvas.painter.setData(_store.data());
            else if (change == PlanStore::Change::Selection)
            {
                const Trip* trip = _store.selectedTrip();
                _canvas.painter.setTrip(trip);
                if (trip)
                    return showDate(trip->outbound.date);
            }
            _canvas.reDraw();
        });
    }
};
