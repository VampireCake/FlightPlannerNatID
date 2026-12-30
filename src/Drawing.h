//
//  Zajednicke boje i pomocne funkcije za crtanje na canvasu.
//
#pragma once
#include "Model.h"
#include <gui/DrawableString.h>
#include <gui/Shape.h>

// Iste boje znace isto na karti, kartici, kalendaru i u uputstvu
enum class Mark : unsigned char { Outbound, Return, Stay, Transfer, Extra };

// Boje za svijetlu i tamnu temu. Svijetla prati ljubicastu boju natID kontrola, a oznake su joj tamnije da se vide na bijelom.
struct Palette
{
    td::ColorID back, panel, text, muted, line;     // kartica i kalendar
    td::ColorID sea, land, border;                  // karta
    td::ColorID bar, selected;                      // lijeva traka i izabrana stavka u njoj
    td::ColorID marks[5];                           // redom kao Mark
    td::ColorID onMark;                             // tekst preko obojene podloge

    td::ColorID color(Mark mark) const { return marks[static_cast<int>(mark)]; }

    static const Palette& get(bool darkMode)
    {
        using ID = td::ColorID;
        static const Palette light{ ID::White, ID::Lavender, ID::Black, ID::DimGray, ID::LightGray,
                                    ID::LightSteelBlue, ID::GhostWhite, ID::DarkGray, ID::Lavender, ID::White,
                                    { ID::RoyalBlue, ID::Chocolate, ID::SeaGreen, ID::DarkOrchid, ID::DarkGoldenRod }, ID::White };
        static const Palette dark{ ID::SysCtrlBack, ID::DarkSlateGray, ID::White, ID::Silver, ID::DimGray,
                                   ID::MidnightBlue, ID::DarkSlateGray, ID::SlateGray, ID::SysCtrlBack, ID::Black,
                                   { ID::DodgerBlue, ID::DarkOrange, ID::MediumSeaGreen, ID::MediumOrchid, ID::GoldenRod }, ID::White };
        return darkMode ? dark : light;
    }
};

namespace draw
{
    inline void text(const td::String& txt, double left, double top, double right, double bottom, gui::Font::ID font,
                     td::ColorID color, td::TextAlignment align = td::TextAlignment::Left)
    {
        if (right <= left || bottom <= top || txt.isEmpty())
            return;
        gui::DrawableString::draw(txt, gui::Rect(left, top, right, bottom), font, color, align, td::VAlignment::Center);
    }

    inline void roundedBox(double left, double top, double right, double bottom, double radius, td::ColorID color)
    {
        gui::Shape shape;
        shape.createRoundedRect(gui::Rect(left, top, right, bottom), radius);
        shape.drawFill(color);
    }

    inline void dot(double x, double y, double radius, td::ColorID fill, td::ColorID border, float borderWidth = 2)
    {
        gui::Shape shape;
        shape.createCircle(gui::Circle(x, y, radius), borderWidth);
        shape.drawFillAndWire(fill, border);
    }

    inline td::String join(const td::String& a, const char* separator, const td::String& b)
    {
        td::String result(a);
        result += separator;
        result += b;
        return result;
    }
}
