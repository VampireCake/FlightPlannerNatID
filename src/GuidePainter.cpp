#include "GuidePainter.h"
#include <algorithm>
#include <sstream>
#include <string>

namespace
{
    constexpr int cColumns = 2;
    constexpr double cMargin = 18, cGap = 12, cHeader = 90, cFooter = 38, cCircle = 15;
    constexpr double cTextLeft = 56;        // tekst je desno od kruga s brojem
}

GuidePainter::GuidePainter()
{
    // Tri grupe: osnovni koraci, dodatni unos po zelji, pregled i dijeljenje
    const auto add = [this](PageID page, const char* title, const char* text, Mark mark)
    {
        _cards.push_back(Card{ page, gui::tr(title), gui::tr(text), mark, {} });
    };
    add(PageID::Cities, "cities", "helpCities", Mark::Outbound);
    add(PageID::Transports, "transport", "helpTransport", Mark::Outbound);
    add(PageID::Trips, "trips", "helpTrips", Mark::Outbound);
    add(PageID::Stays, "stays", "helpStays", Mark::Stay);
    add(PageID::Transfers, "transfers", "helpTransfers", Mark::Stay);
    add(PageID::Map, "map", "helpMap", Mark::Return);
    add(PageID::Calendar, "calendar", "helpCalendar", Mark::Return);
    add(PageID::Trips, "shareTitle", "helpShare", Mark::Return);
}

std::vector<td::String> GuidePainter::wrap(const td::String& text, double width, gui::Font::ID font)
{
    std::vector<td::String> lines;
    std::istringstream words(text.c_str());
    td::String line;
    for (std::string word; words >> word;)
    {
        const td::String longer = line.isEmpty() ? td::String(word.c_str()) : draw::join(line, " ", word.c_str());
        gui::Size size;
        gui::DrawableString::measure(longer, size, font);
        if (size.width > width && !line.isEmpty())
        {
            lines.push_back(line);
            line = word.c_str();
        }
        else
            line = longer;
    }
    lines.push_back(line);
    return lines;
}

gui::Rect GuidePainter::cardRect(size_t index) const
{
    const int row = static_cast<int>(index) / cColumns, column = static_cast<int>(index) % cColumns;
    const int nRows = (static_cast<int>(_cards.size()) + cColumns - 1) / cColumns;
    const double width = (_size.width - 2 * cMargin - (cColumns - 1) * cGap) / cColumns;
    const double height = std::min(120.0, (_size.height - cHeader - cFooter - (nRows - 1) * cGap) / nRows);
    const double left = cMargin + column * (width + cGap), top = cHeader + row * (height + cGap);
    return gui::Rect(left, top, left + width, top + height);
}

void GuidePainter::setSize(const gui::Size& size)
{
    _size = size;
    const gui::Rect first = cardRect(0);
    const bool isSmall = first.bottom - first.top < 118;       // u manjem prozoru i slova su manja
    _font = isSmall ? gui::Font::ID::SystemSmaller : gui::Font::ID::SystemNormal;
    _lineHeight = isSmall ? 16 : 20;
    for (size_t i = 0; i < _cards.size(); ++i)
    {
        const gui::Rect r = cardRect(i);
        _cards[i].lines = wrap(_cards[i].text, r.right - r.left - cTextLeft - 14, _font);
    }
}

int GuidePainter::cardAt(const gui::Point& pt) const
{
    for (size_t i = 0; i < _cards.size(); ++i)
    {
        const gui::Rect r = cardRect(i);
        if (pt.x >= r.left && pt.x <= r.right && pt.y >= r.top && pt.y <= r.bottom)
            return static_cast<int>(i);
    }
    return -1;
}

// Legenda: sta znaci koja boja
void GuidePainter::drawGroups(const Palette& palette) const
{
    const struct { const char* key; Mark mark; } groups[] = {
        { "helpBasic", Mark::Outbound }, { "helpOptional", Mark::Stay }, { "helpView", Mark::Return } };
    double x = cMargin;
    for (const auto& group : groups)
    {
        const td::String text = gui::tr(group.key);
        gui::Size size;
        gui::DrawableString::measure(text, size, gui::Font::ID::SystemBold);
        draw::dot(x + 6, 73, 5, palette.color(group.mark), palette.back, 1);
        draw::text(text, x + 18, 62, x + 28 + size.width, 84, gui::Font::ID::SystemBold, palette.text);
        x += size.width + 44;
    }
}

void GuidePainter::draw(bool darkMode) const
{
    const Palette& palette = Palette::get(darkMode);
    gui::Shape::drawRect(gui::Rect(0, 0, _size.width, _size.height), palette.back);
    const double right = _size.width - cMargin;
    draw::text(gui::tr("helpTitle"), cMargin, 8, right, 38, gui::Font::ID::SystemLargestBold, palette.text);
    draw::text(gui::tr("helpInfo"), cMargin, 38, right, 60, gui::Font::ID::SystemNormal, palette.muted);
    drawGroups(palette);

    for (size_t i = 0; i < _cards.size(); ++i)
    {
        const Card& card = _cards[i];
        const gui::Rect r = cardRect(i);
        draw::roundedBox(r.left, r.top, r.right, r.bottom, 10, palette.panel);
        const double x = r.left + 28, y = r.top + 27;
        draw::dot(x, y, cCircle, palette.color(card.mark), palette.panel);
        td::String number;
        number.format("%d", static_cast<int>(i) + 1);
        draw::text(number, x - cCircle, y - 11, x + cCircle, y + 11, gui::Font::ID::SystemBold, palette.onMark,
                   td::TextAlignment::Center);
        draw::text(card.title, r.left + cTextLeft, y - 13, r.right - 14, y + 13, gui::Font::ID::SystemLargerBold, palette.text);
        double top = r.top + 42;
        for (const td::String& line : card.lines)
        {
            draw::text(line, r.left + cTextLeft, top, r.right - 6, top + _lineHeight, _font, palette.text);
            top += _lineHeight;
        }
    }
    const double top = _size.height - cFooter + 4;
    draw::text(gui::tr("aboutLine"), cMargin, top, right, top + 22, gui::Font::ID::SystemNormal, palette.muted, td::TextAlignment::Center);
}
