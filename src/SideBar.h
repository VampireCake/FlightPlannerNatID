//
//  Traka s ikonama lijevo. Isto radi i gui::VerticalNavigator, ali se njemu ne mogu zadati boje,
//  pa se izabrana stavka slabo vidi u svijetloj temi.
//
#pragma once
#include "Drawing.h"
#include "MenuIDs.h"
#include <gui/Application.h>
#include <gui/Canvas.h>
#include <gui/Image.h>
#include <algorithm>

class SideBar : public gui::Canvas
{
    static constexpr int cItems = static_cast<int>(PageID::Count);
    static constexpr double cWidth = 128, cMaxHeight = 62, cImage = 32;

    gui::Image _images[cItems];             // redoslijed odgovara nabrajanju PageID
    td::String _titles[cItems];
    std::function<void(PageID)> _onSelected;
    int _selected = 0;
    gui::Size _size = { 0, 0 };

    double itemHeight() const { return std::min(cMaxHeight, _size.height / cItems); }

    void onResize(const gui::Size& newSize) override { _size = newSize; }

    void onDraw(const gui::Rect&) override
    {
        const Palette& palette = Palette::get(gui::Application::isDarkMode());
        gui::Shape::drawRect(gui::Rect(0, 0, _size.width, _size.height), palette.bar);
        const double height = itemHeight();
        for (int i = 0; i < cItems; ++i)
        {
            const double top = i * height;
            if (i == _selected)
            {
                draw::roundedBox(4, top + 2, _size.width - 4, top + height - 2, 8, palette.selected);
                draw::roundedBox(4, top + 10, 8, top + height - 10, 2, palette.color(Mark::Transfer));
            }
            const double left = (_size.width - cImage) / 2;
            _images[i].draw(gui::Rect(left, top + 5, left + cImage, top + 5 + cImage));
            const gui::Font::ID font = i == _selected ? gui::Font::ID::SystemBold : gui::Font::ID::SystemNormal;
            draw::text(_titles[i], 8, top + 5 + cImage, _size.width - 6, top + height - 3, font, palette.text, td::TextAlignment::Center);
        }
    }

    void onPrimaryButtonPressed(const gui::InputDevice& inputDevice) override
    {
        const int item = static_cast<int>(inputDevice.getFramePoint().y / itemHeight());
        if (item < 0 || item >= cItems || item == _selected)
            return;
        select(static_cast<PageID>(item));
        _onSelected(static_cast<PageID>(item));
    }
public:
    SideBar(const std::function<void(PageID)>& onSelected)
    : gui::Canvas({ gui::InputDevice::Event::PrimaryClicks })
    , _images{ ":trips", ":cities", ":transport", ":stays", ":transfers", ":map", ":calendar", ":guide" }
    , _titles{ gui::tr("trips"), gui::tr("cities"), gui::tr("transport"), gui::tr("stays"), gui::tr("transfers"),
               gui::tr("map"), gui::tr("calendar"), gui::tr("guide") }
    , _onSelected(onSelected)
    {
        enableResizeEvent(true);
        setSizeLimits(static_cast<td::UINT2>(cWidth), gui::Control::Limit::Fixed);
    }

    void select(PageID page)
    {
        _selected = static_cast<int>(page);
        reDraw();
    }
};
