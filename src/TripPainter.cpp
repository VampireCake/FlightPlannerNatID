#include "TripPainter.h"
#include "Format.h"
#include <algorithm>

td::String TripPainter::kindName(TransportKind kind)
{
    static const char* const keys[cTransportKinds] = { "plane", "bus", "train", "ship", "other" };
    const int pos = static_cast<int>(kind);
    return gui::tr(keys[pos >= 0 && pos < cTransportKinds ? pos : cTransportKinds - 1]);
}

td::String TripPainter::kindName(TransferKind kind)
{
    static const char* const keys[cTransferKinds] = { "bus", "metro", "tram", "train", "taxi", "walk", "other" };
    const int pos = static_cast<int>(kind);
    return gui::tr(keys[pos >= 0 && pos < cTransferKinds ? pos : cTransferKinds - 1]);
}

td::String TripPainter::stayName(const Trip& trip)
{
    if (trip.stay.id != 0)
        return trip.stay.name;
    return gui::tr(trip.hasStayPrice ? "stayEstimate" : "stayUnknown");
}

void TripPainter::addTransport(const Transport& t)
{
    Step step;
    const bool isReturn = t.direction == Direction::Return;
    step.mark = isReturn ? Mark::Return : Mark::Outbound;
    step.date = fmt::shortDate(t.date);
    step.title = draw::join(t.origin, " \xE2\x86\x92 ", t.destination);
    step.details = kindName(t.kind);
    if (t.extra > 0)
    {
        // Npr. "Avion, 59,00 + 25,00 EUR": karta i dodatni troskovi
        step.details = draw::join(step.details, ", ", fmt::amount(t.price));
        step.details = draw::join(step.details, " + ", fmt::money(t.extra));
    }
    if (!t.note.isEmpty())
        step.details = draw::join(step.details, ", ", t.note);
    step.cost = t.total();
    step.showCost = true;
    _steps.push_back(step);
}

void TripPainter::addTransfer(bool exists, const Transfer& t, const td::String& station, const td::String& stay, bool isArrival)
{
    if (!exists)
        return;
    Step step;
    step.mark = Mark::Transfer;
    step.title = isArrival ? draw::join(station, " \xE2\x86\x92 ", stay) : draw::join(stay, " \xE2\x86\x92 ", station);
    step.details = kindName(t.kind);
    if (!t.line.isEmpty())
        step.details = draw::join(step.details, " ", t.line);
    step.details = draw::join(step.details, ", ", fmt::minutes(t.travelMinutes));
    if (t.waitMinutes > 0)
    {
        step.details = draw::join(step.details, ", ", gui::tr("waitInline"));
        step.details = draw::join(step.details, " ", fmt::minutes(t.waitMinutes));
    }
    step.cost = t.price;
    step.showCost = true;
    _steps.push_back(step);
}

void TripPainter::setTrip(const Trip* pTrip)
{
    _steps.clear();
    _hasTrip = pTrip != nullptr;
    if (!pTrip)
        return;
    _trip = *pTrip;
    const td::String stay = _trip.stay.id != 0 ? _trip.stay.name : gui::tr("stay");

    addTransport(_trip.outbound);
    addTransfer(_trip.hasArrival, _trip.arrival, _trip.outbound.destination, stay, true);
    Step step;
    step.mark = Mark::Stay;
    step.title = stayName(_trip);
    step.details.format("%d x ", _trip.nights);
    step.details += fmt::money(_trip.stay.nightPrice);
    if (!_trip.stay.note.isEmpty())
        step.details = draw::join(step.details, ", ", _trip.stay.note);
    if (!_trip.hasStayPrice)
        step.details = gui::tr("stayUnknownInfo");
    step.cost = _trip.lodging;
    step.showCost = _trip.hasStayPrice;
    _steps.push_back(step);
    addTransfer(_trip.hasDeparture, _trip.departure, _trip.inbound.origin, stay, false);
    addTransport(_trip.inbound);
}

double TripPainter::drawHeader(double width, double margin, const Palette& palette) const
{
    const double height = 84;
    draw::roundedBox(margin, margin, width - margin, margin + height, 10, palette.panel);
    const double left = margin + 16, right = width - margin - 16;
    const double priceWidth = std::min(170.0, (right - left) * 0.42);
    draw::text(_trip.city.name, left, margin + 10, right - priceWidth, margin + 42, gui::Font::ID::SystemLargestBold, palette.text);
    td::String dates = draw::join(fmt::date(_trip.outbound.date), " \xE2\x80\x93 ", fmt::date(_trip.inbound.date));
    draw::text(dates, left, margin + 42, right - priceWidth, margin + 60, gui::Font::ID::SystemNormal, palette.muted);
    td::String nights;
    nights.format("%d", _trip.nights);
    nights = draw::join(gui::tr("nights"), ": ", nights);
    draw::text(nights, left, margin + 60, right - priceWidth, margin + 77, gui::Font::ID::SystemSmaller, palette.muted);
    draw::text(gui::tr("total"), right - priceWidth, margin + 14, right, margin + 32, gui::Font::ID::SystemSmaller, palette.muted,
               td::TextAlignment::Right);
    draw::text(fmt::money(_trip.total), right - priceWidth, margin + 32, right, margin + 64, gui::Font::ID::SystemLargestBold,
               palette.text, td::TextAlignment::Right);
    return margin + height;
}

double TripPainter::drawSteps(double width, double height, double top, double margin, const Palette& palette) const
{
    // Redovi se zbijaju kad je prozor nizak, da struktura troska ostane vidljiva
    const double rowHeight = std::clamp((height - top - 170) / static_cast<double>(_steps.size()), 42.0, 62.0);
    const double lineX = margin + 66;
    for (size_t i = 0; i < _steps.size(); ++i)
    {
        const Step& step = _steps[i];
        const double y = top + rowHeight * static_cast<double>(i);
        const double midY = y + rowHeight / 2;
        if (i + 1 < _steps.size())
            gui::Shape::drawLine(gui::Point(lineX, midY), gui::Point(lineX, midY + rowHeight), palette.line, 3);
        draw::text(step.date, margin, midY - 10, lineX - 14, midY + 10, gui::Font::ID::SystemBold, palette.text, td::TextAlignment::Right);
        draw::dot(lineX, midY, 7, palette.color(step.mark), palette.back, 3);
        const double costLeft = width - margin - 100;
        draw::text(step.title, lineX + 18, midY - 19, costLeft - 6, midY + 1, gui::Font::ID::SystemBold, palette.text);
        draw::text(step.details, lineX + 18, midY + 1, costLeft - 6, midY + 19, gui::Font::ID::SystemSmaller, palette.muted);
        if (step.showCost)
            draw::text(fmt::money(step.cost), costLeft, midY - 10, width - margin, midY + 10, gui::Font::ID::SystemNormal,
                       palette.text, td::TextAlignment::Right);
    }
    return top + rowHeight * static_cast<double>(_steps.size());
}

void TripPainter::drawCosts(double width, double top, double margin, const Palette& palette) const
{
    const struct { const char* key; Cents cost; Mark mark; } parts[] = {
        { "costTickets", _trip.tickets, Mark::Outbound }, { "costExtras", _trip.extras, Mark::Extra },
        { "costLodging", _trip.lodging, Mark::Stay }, { "costTransfers", _trip.transfers, Mark::Transfer } };

    draw::text(gui::tr("costBreakdown"), margin, top, width - margin, top + 20, gui::Font::ID::SystemBold, palette.text);
    const double barWidth = width - 2 * margin;
    double x = margin;
    for (const auto& part : parts)
    {
        if (part.cost <= 0 || _trip.total <= 0)
            continue;
        const double w = barWidth * part.cost / _trip.total;
        gui::Shape::drawRect(gui::Rect(x, top + 26, x + std::max(w - 2, 1.0), top + 44), palette.color(part.mark));
        x += w;
    }
    // Legenda u dvije kolone
    int pos = 0;
    for (const auto& part : parts)
    {
        const double left = margin + (pos % 2) * barWidth / 2, y = top + 54 + (pos / 2) * 24;
        const double right = left + barWidth / 2 - 14;
        ++pos;
        gui::Shape::drawRect(gui::Rect(left, y + 5, left + 10, y + 15), palette.color(part.mark));
        draw::text(gui::tr(part.key), left + 16, y, right - 76, y + 20, gui::Font::ID::SystemSmaller, palette.muted);
        draw::text(fmt::money(part.cost), right - 90, y, right, y + 20, gui::Font::ID::SystemSmaller, palette.text, td::TextAlignment::Right);
    }
}

void TripPainter::drawGuide(double width, double margin, const Palette& palette) const
{
    static const char* const titles[] = { "guideStep1", "guideStep2", "guideStep3" };
    static const char* const details[] = { "guideInfo1", "guideInfo2", "guideInfo3" };
    draw::text(gui::tr("guideTitle"), margin, margin, width - margin, margin + 34, gui::Font::ID::SystemLargestBold, palette.text);
    const double rowHeight = 76, circle = 16, x = margin + circle + 2;
    for (int i = 0; i < 3; ++i)
    {
        const double y = margin + 78 + i * rowHeight;
        const bool done = i < static_cast<int>(_nextStep), current = i == static_cast<int>(_nextStep);
        td::ColorID color = palette.line;
        if (done)
            color = palette.color(Mark::Stay);
        else if (current)
            color = palette.color(Mark::Outbound);
        if (i < 2)
            gui::Shape::drawLine(gui::Point(x, y), gui::Point(x, y + rowHeight), palette.line, 3);
        draw::dot(x, y, circle, color, palette.back, 3);
        td::String label("\xE2\x9C\x93");         // kvacica za zavrsen korak
        if (!done)
            label.format("%d", i + 1);
        draw::text(label, x - circle, y - 11, x + circle, y + 11, gui::Font::ID::SystemBold,
                   done || current ? palette.onMark : palette.text, td::TextAlignment::Center);
        const double left = x + circle + 14;
        draw::text(gui::tr(titles[i]), left, y - 21, width - margin, y + 1, gui::Font::ID::SystemBold, palette.text);
        draw::text(gui::tr(details[i]), left, y + 1, width - margin, y + 21, gui::Font::ID::SystemSmaller, palette.muted);
    }
}

void TripPainter::draw(const gui::Size& size, bool darkMode) const
{
    const Palette& palette = Palette::get(darkMode);
    gui::Shape::drawRect(gui::Rect(0, 0, size.width, size.height), palette.back);
    const double margin = 16;
    if (!_hasTrip && _nextStep != NextStep::CompareTrips)
        return drawGuide(size.width, margin, palette);
    if (!_hasTrip)
    {
        draw::text(gui::tr("noTripSelected"), margin, size.height / 2 - 20, size.width - margin, size.height / 2 + 20,
                   gui::Font::ID::SystemNormal, palette.muted, td::TextAlignment::Center);
        return;
    }
    double y = drawHeader(size.width, margin, palette);
    y = drawSteps(size.width, size.height, y + 10, margin, palette);
    drawCosts(size.width, y + 12, margin, palette);
}
