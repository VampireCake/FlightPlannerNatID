#include "CalendarPainter.h"
#include "Format.h"
#include <algorithm>

namespace
{
    constexpr double cHeader = 28;

    int daysInMonth(int year, int month)
    {
        const td::Date first(year, month, 1);
        const td::Date next = month == 12 ? td::Date(year + 1, 1, 1) : td::Date(year, month + 1, 1);
        return fmt::dayNumber(next) - fmt::dayNumber(first);
    }

    // 0 = ponedjeljak. 1.1.1970. je bio cetvrtak.
    int weekday(int dayNumber)
    {
        return (dayNumber + 3) % 7;
    }
}

void CalendarPainter::setData(const PlanData& data)
{
    _transports = data.transports;
    _cities = data.cities;
}

void CalendarPainter::setTrip(const Trip* pTrip)
{
    _hasTrip = pTrip != nullptr;
    if (!pTrip)
        return;
    _tripFirst = fmt::dayNumber(pTrip->outbound.date);
    _tripLast = fmt::dayNumber(pTrip->inbound.date);
    _outboundID = pTrip->outbound.id;
    _returnID = pTrip->inbound.id;
}

void CalendarPainter::setToday(const td::Date& today)
{
    _today = fmt::dayNumber(today);
}

void CalendarPainter::showMonth(int year, int month)
{
    _year = std::clamp(year, 1971, 3000);
    _month = std::clamp(month, 1, 12);
}

void CalendarPainter::moveMonths(int delta)
{
    const int months = _year * 12 + _month - 1 + delta;
    showMonth(months / 12, months % 12 + 1);
}

td::String CalendarPainter::title() const
{
    char key[16];
    std::snprintf(key, sizeof(key), "month%d", _month);
    td::String result = gui::tr(key);
    td::String year;
    year.format(" %d", _year);
    result += year;
    return result;
}

td::Date CalendarPainter::dateAt(const gui::Point& pt, const gui::Size& size) const
{
    const int first = fmt::dayNumber(td::Date(_year, _month, 1));
    const int offset = weekday(first), nDays = daysInMonth(_year, _month);
    const int nWeeks = (offset + nDays + 6) / 7;
    if (pt.y < cHeader || pt.x < 0 || pt.x >= size.width || pt.y >= size.height)
        return td::Date();
    const int column = static_cast<int>(pt.x / (size.width / 7));
    const int row = static_cast<int>((pt.y - cHeader) / ((size.height - cHeader) / nWeeks));
    const int day = row * 7 + column - offset + 1;
    return day >= 1 && day <= nDays ? td::Date(_year, _month, day) : td::Date();
}

void CalendarPainter::draw(const gui::Size& size, bool darkMode) const
{
    const Palette& palette = Palette::get(darkMode);
    gui::Shape::drawRect(gui::Rect(0, 0, size.width, size.height), palette.back);
    if (size.width < 70 || size.height < 100)
        return;

    const int first = fmt::dayNumber(td::Date(_year, _month, 1));
    const int offset = weekday(first), nDays = daysInMonth(_year, _month);
    const int nWeeks = (offset + nDays + 6) / 7;
    const double colWidth = size.width / 7, rowHeight = (size.height - cHeader) / nWeeks;

    for (int i = 0; i < 7; ++i)
    {
        char key[16];
        std::snprintf(key, sizeof(key), "weekday%d", i + 1);
        draw::text(gui::tr(key), i * colWidth, 0, (i + 1) * colWidth, cHeader, gui::Font::ID::SystemBold, palette.muted, td::TextAlignment::Center);
    }

    for (int day = 1; day <= nDays; ++day)
    {
        const int number = first + day - 1;
        const int cell = offset + day - 1;
        const double left = (cell % 7) * colWidth, top = cHeader + (cell / 7) * rowHeight;
        const double right = left + colWidth, bottom = top + rowHeight;
        if (cell % 7 >= 5)
            gui::Shape::drawRect(gui::Rect(left, top, right, bottom), palette.panel);
        gui::Shape::drawRect(gui::Rect(left, top, right, bottom), palette.line, 1);

        // Traka boravka ide od sredine dana polaska do sredine dana povratka
        if (_hasTrip && number >= _tripFirst && number <= _tripLast)
        {
            const double from = number == _tripFirst ? left + colWidth / 2 : left;
            const double to = number == _tripLast ? left + colWidth / 2 : right;
            gui::Shape::drawRect(gui::Rect(from, bottom - 8, to, bottom - 3), palette.color(Mark::Stay));
        }

        td::String label;
        label.format("%d", day);
        if (number == _today)
            draw::roundedBox(left + 4, top + 3, left + 30, top + 23, 10, palette.line);
        draw::text(label, left + 4, top + 3, left + 30, top + 23, number == _today ? gui::Font::ID::SystemBold : gui::Font::ID::SystemNormal,
                   palette.text, td::TextAlignment::Center);

        std::vector<const Transport*> onDay;
        for (const auto& t : _transports)
            if (fmt::dayNumber(t.date) == number)
                onDay.push_back(&t);
        const int maxChips = std::max(1, static_cast<int>((rowHeight - 38) / 20));
        double y = top + 26;
        for (size_t i = 0; i < onDay.size(); ++i)
        {
            if (static_cast<int>(i) == maxChips - 1 && static_cast<int>(onDay.size()) > maxChips)
            {
                td::String more;
                more.format("+%d", static_cast<int>(onDay.size() - i));
                draw::text(more, left + 6, y, right - 4, y + 18, gui::Font::ID::SystemSmaller, palette.muted);
                break;
            }
            const Transport& t = *onDay[i];
            const bool isReturn = t.direction == Direction::Return;
            const td::ColorID color = palette.color(isReturn ? Mark::Return : Mark::Outbound);
            const bool selected = _hasTrip && (t.id == _outboundID || t.id == _returnID);
            if (selected)
                draw::roundedBox(left + 4, y, right - 4, y + 18, 4, color);
            else
                gui::Shape::drawRect(gui::Rect(left + 4, y + 2, left + 8, y + 16), color);
            const City* city = findByID(_cities, t.cityID);
            td::String text(isReturn ? "\xE2\x86\x90 " : "\xE2\x86\x92 ");
            if (city)
                text += city->name;
            if (colWidth > 120)
            {
                text += "  ";
                text += fmt::money(t.total());
            }
            draw::text(text, left + 12, y, right - 6, y + 18, gui::Font::ID::SystemSmaller, selected ? palette.onMark : palette.text);
            y += 20;
        }
    }
}
