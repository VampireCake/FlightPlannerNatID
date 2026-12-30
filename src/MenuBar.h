#pragma once
#include "MenuIDs.h"
#include <gui/MenuBar.h>

class MenuBar : public gui::MenuBar
{
    gui::SubMenu _app;
    gui::SubMenu _plan;
    gui::SubMenu _view;
    gui::SubMenu _exchange;
    gui::SubMenu _help;
public:
    MenuBar()
    : gui::MenuBar(5)
    , _app(cMenuApp, tr("menuApp"), 3)
    , _plan(cMenuPlan, tr("menuPlan"), 6)
    , _view(cMenuView, tr("menuView"), static_cast<size_t>(PageID::Count))
    , _exchange(cMenuExchange, tr("menuExchange"), 11)
    , _help(cMenuHelp, tr("menuHelp"), 2)
    {
        auto& app = _app.getItems();
        app[0].initAsActionItem(tr("settings"), cActSettings, ",");
        app[1].initAsSeparator();
        app[2].initAsQuitAppActionItem(tr("quit"), "q");

        auto& plan = _plan.getItems();
        plan[0].initAsActionItem(tr("planNew"), cActNew, "n");
        plan[1].initAsActionItem(tr("planOpen"), cActOpen, "o");
        plan[2].initAsActionItem(tr("planSaveAs"), cActSaveAs, "s");
        plan[3].initAsSeparator();
        plan[4].initAsActionItem(tr("planMine"), cActMine);
        plan[5].initAsActionItem(tr("planExample"), cActExample);

        static const char* const pages[] = { "trips", "cities", "transport", "stays", "transfers", "map", "calendar", "guide" };
        auto& view = _view.getItems();
        for (int i = 0; i < static_cast<int>(PageID::Count); ++i)
        {
            const char shortCut[] = { static_cast<char>('1' + i), 0 };
            view[i].initAsActionItem(tr(pages[i]), static_cast<td::BYTE>(i + 1), shortCut);
        }

        auto& exchange = _exchange.getItems();
        exchange[0].initAsActionItem(tr("tripPDF"), cActTripPDF, "p");
        exchange[1].initAsActionItem(tr("mapPDF"), cActMapPDF);
        exchange[2].initAsSeparator();
        exchange[3].initAsActionItem(tr("exportTrips"), cActExportTrips);
        exchange[4].initAsActionItem(tr("exportTransports"), cActExportTransports);
        exchange[5].initAsSeparator();
        exchange[6].initAsActionItem(tr("importTransports"), cActImportTransports);
        exchange[7].initAsSeparator();
        exchange[8].initAsActionItem(tr("copyPlan"), cActCopyPlan);
        exchange[9].initAsActionItem(tr("copyTrip"), cActCopyTrip);
        exchange[10].initAsActionItem(tr("pasteCode"), cActPasteCode);

        auto& help = _help.getItems();
        help[0].initAsActionItem(tr("guide"), cActGuide);
        help[1].initAsActionItem(tr("about"), cActAbout);

        _menus[0] = &_app;
        _menus[1] = &_plan;
        _menus[2] = &_view;
        _menus[3] = &_exchange;
        _menus[4] = &_help;
    }
};
