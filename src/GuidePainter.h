//
//  Uputstvo: kartica za svaki dio aplikacije, obojena po grupi, i podaci o projektu na dnu.
//
#pragma once
#include "Drawing.h"
#include "MenuIDs.h"
#include <vector>

class GuidePainter
{
    struct Card
    {
        PageID page;            // ekran koji kartica otvara
        td::String title;
        td::String text;
        Mark mark;              // boja govori kojoj grupi kartica pripada
        std::vector<td::String> lines;      // tekst prelomljen na sirinu kartice
    };

    std::vector<Card> _cards;
    gui::Size _size = { 0, 0 };
    gui::Font::ID _font = gui::Font::ID::SystemNormal;
    double _lineHeight = 20;

    gui::Rect cardRect(size_t index) const;
    static std::vector<td::String> wrap(const td::String& text, double width, gui::Font::ID font);
    void drawGroups(const Palette& palette) const;
public:
    GuidePainter();
    void setSize(const gui::Size& size);
    // Redni broj kartice na zadanoj tacki, -1 ako je nema
    int cardAt(const gui::Point& pt) const;
    PageID pageOf(int card) const { return _cards[card].page; }
    void draw(bool darkMode) const;
};
