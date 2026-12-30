//
//  Dijalog u koji se zalijepi poruka s kodom plana
//
#pragma once
#include "ShareCode.h"
#include <gui/Dialog.h>
#include <gui/GridComposer.h>
#include <gui/GridLayout.h>
#include <gui/Label.h>
#include <gui/LineEdit.h>
#include <gui/View.h>

class ViewCode : public gui::View
{
    gui::Label _lblHint;
    gui::LineEdit _code;
    gui::Label _lblError;
    gui::GridLayout _gl;
public:
    ViewCode()
    : _lblHint(tr("codeHint"))
    , _lblError(" ")
    , _gl(3, 1)
    {
        _lblError.setTextColor(td::Accent::Error);
        gui::GridComposer gc(_gl);
        gc.appendRow(_lblHint);
        gc.appendRow(_code);
        gc.appendRow(_lblError);
        setLayout(&_gl);
    }

    bool read(SharedPlan& plan)
    {
        const bool ok = share::decode(_code.getText().c_str(), plan);
        _lblError.setTitle(ok ? td::String(" ") : tr("errCode"));
        return ok;
    }
};

class DialogCode : public gui::Dialog
{
    ViewCode _view;

    // Uz neispravan kod dijalog ostaje otvoren
    bool onClick(gui::Dialog::Button::ID btnID, gui::Button*) override
    {
        SharedPlan plan;
        return btnID != gui::Dialog::Button::ID::OK || readPlan(plan);
    }
public:
    DialogCode(gui::Frame* pFrame, td::UINT4 wndID)
    : gui::Dialog(pFrame, { { gui::Dialog::Button::ID::OK, gui::tr("Ok"), gui::Button::Type::Default },
                            { gui::Dialog::Button::ID::Cancel, gui::tr("Cancel") } }, gui::Size(560, 130), wndID)
    {
        setTitle(tr("pasteCode"));
        setCentralView(&_view);
    }

    // Glavni prozor dobija klik prije samog dijaloga, pa kod cita odavde
    bool readPlan(SharedPlan& plan) { return _view.read(plan); }
};
