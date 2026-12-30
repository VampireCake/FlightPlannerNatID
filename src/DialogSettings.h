//
//  Postavke: jezik, polazni grad i natpisi na alatnoj traci
//
#pragma once
#include "Format.h"
#include <gui/Application.h>
#include <gui/CheckBox.h>
#include <gui/ComboBox.h>
#include <gui/Dialog.h>
#include <gui/GridComposer.h>
#include <gui/GridLayout.h>
#include <gui/Label.h>
#include <gui/LineEdit.h>
#include <gui/ToolBar.h>
#include <gui/View.h>

class ViewSettings : public gui::View
{
    gui::Label _lblLanguage, _lblHome;
    gui::ComboBox _language;
    gui::LineEdit _home;
    gui::CheckBox _labels;
    gui::GridLayout _gl;
    int _initialLanguage = 0;
public:
    ViewSettings(gui::ToolBar& toolBar)
    : _lblLanguage(tr("language"))
    , _lblHome(tr("homeCity"))
    , _labels(tr("toolbarLabels"))
    , _gl(3, 2)
    {
        auto properties = getAppProperties();
        for (const auto& language : getSupportedLanguages())
            _language.addItem(language.getDescription());
        _initialLanguage = getTranslationLanguageIndex();
        _language.selectIndex(_initialLanguage, false);
        _language.sizeToFit();
        _home.setText(properties->getValue("homeCity", "Sarajevo"), false);
        _home.setToolTip(tr("homeCityTT"));
        _labels.setChecked(properties->getTBLabelVisibility(mu::IAppProperties::ToolBarType::Main, true), false);
        _labels.onClick([this, &toolBar]() { toolBar.showLabels(_labels.isChecked()); });

        gui::GridComposer gc(_gl);
        gc.appendRow(_lblLanguage) << _language;
        gc.appendRow(_lblHome) << _home;
        gc.appendRow(_labels, 0);
        setLayout(&_gl);
    }

    bool isLanguageChanged() const { return _language.getSelectedIndex() != _initialLanguage; }
    td::String homeCity() const { return fmt::trim(_home.getText()); }

    void save()
    {
        auto properties = getAppProperties();
        const auto& languages = getSupportedLanguages();
        const int pos = _language.getSelectedIndex();
        if (pos >= 0 && pos < static_cast<int>(languages.size()))
            properties->setValue("translation", languages[pos].getExtension());
        properties->setValue("homeCity", homeCity());
        properties->save();
    }
};

class DialogSettings : public gui::Dialog
{
    ViewSettings _view;

    bool onClick(gui::Dialog::Button::ID btnID, gui::Button*) override
    {
        if (btnID == gui::Dialog::Button::ID::OK)
            _view.save();
        return true;
    }
public:
    DialogSettings(gui::Frame* pFrame, gui::ToolBar& toolBar, td::UINT4 wndID)
    : gui::Dialog(pFrame, { { gui::Dialog::Button::ID::OK, gui::tr("Ok"), gui::Button::Type::Default },
                            { gui::Dialog::Button::ID::Cancel, gui::tr("Cancel") } }, gui::Size(420, 140), wndID)
    , _view(toolBar)
    {
        setTitle(tr("settings"));
        setCentralView(&_view);
    }

    const ViewSettings& settings() const { return _view; }
};
