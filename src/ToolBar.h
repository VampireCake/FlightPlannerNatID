#pragma once
#include "MenuIDs.h"
#include <gui/DrawableString.h>
#include <gui/Image.h>
#include <gui/ToolBar.h>
#include <algorithm>

// Samo radnje nad planom; ekrani se biraju lijevo
class ToolBar : public gui::ToolBar
{
    gui::Image _imgNew, _imgOpen, _imgSave, _imgPDF, _imgSettings;

    static double widthOf(const td::String& text)
    {
        gui::Size size;
        gui::DrawableString::measure(text, size, gui::Font::ID::SystemSmaller);
        return size.width;
    }

    // natID pravi dugme siroko koliko i natpis. Natpisi se zato dopune razmacima do iste sirine,
    // pa su ikone jednako udaljene na svakom jeziku.
    static td::String label(const char* key)
    {
        double width = 0;
        for (const char* other : { "tbNew", "tbOpen", "tbSaveAs", "tbPDF", "settings" })
            width = std::max(width, widthOf(gui::tr(other)));
        const td::String space("\xC2\xA0");             // razmak koji se ne skracuje
        td::String text = gui::tr(key);
        while (widthOf(text) < width)
        {
            td::String wider(space);
            wider += text;
            wider += space;
            text = wider;
        }
        return text;
    }
public:
    ToolBar()
    : gui::ToolBar("mainTB", 5)
    , _imgNew(":new")
    , _imgOpen(":open")
    , _imgSave(":save")
    , _imgPDF(":pdf")
    , _imgSettings(":settings")
    {
        addItem(label("tbNew"), &_imgNew, tr("planNew"), cMenuPlan, 0, 0, cActNew);
        addItem(label("tbOpen"), &_imgOpen, tr("planOpen"), cMenuPlan, 0, 0, cActOpen);
        addItem(label("tbSaveAs"), &_imgSave, tr("planSaveAs"), cMenuPlan, 0, 0, cActSaveAs);
        addItem(label("tbPDF"), &_imgPDF, tr("tripPDF"), cMenuExchange, 0, 0, cActTripPDF);
        addItem(label("settings"), &_imgSettings, tr("settings"), cMenuApp, 0, 0, cActSettings);
    }
};
