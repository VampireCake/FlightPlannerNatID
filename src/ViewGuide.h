//
//  Ekran s uputstvom; klik na karticu otvara ekran o kojem ona govori
//
#pragma once
#include "GuidePainter.h"
#include "Page.h"
#include <gui/Application.h>
#include <gui/Canvas.h>

class GuideCanvas : public gui::Canvas
{
    GuidePainter _painter;
    ShowPage _showPage;

    void onResize(const gui::Size& newSize) override { _painter.setSize(newSize); }
    void onDraw(const gui::Rect&) override { _painter.draw(gui::Application::isDarkMode()); }
    void onPrimaryButtonReleased(const gui::InputDevice& inputDevice) override
    {
        const int card = _painter.cardAt(inputDevice.getFramePoint());
        if (card >= 0)
            _showPage(_painter.pageOf(card));
    }
public:
    GuideCanvas(const ShowPage& showPage)
    : gui::Canvas({ gui::InputDevice::Event::PrimaryClicks })
    , _showPage(showPage)
    {
        enableResizeEvent(true);
        setSizeLimits(560, gui::Control::Limit::UseAsMin, 420, gui::Control::Limit::UseAsMin);
    }
};

class ViewGuide : public gui::View
{
    GuideCanvas _canvas;
    gui::HorizontalLayout _hl;
public:
    ViewGuide(const ShowPage& showPage)
    : _canvas(showPage)
    , _hl(1)
    {
        _hl << _canvas;
        setLayout(&_hl);
    }
};
