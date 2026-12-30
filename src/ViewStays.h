//
//  Konkretni smjestaji: vise alternativa za isti grad (napredni unos)
//
#pragma once
#include "CityItemsPage.h"

class ViewStays : public CityItemsPage
{
    gui::Label _lblInfo, _lblName, _lblPrice, _lblNote;
    gui::LineEdit _name, _note;
    gui::NumericEdit _price;
    gui::GridLayout _gl;

    bool saveForm(td::INT4 id) override
    {
        if (!checkCity())
            return false;
        Stay stay;
        stay.id = id;
        stay.cityID = _city.selectedID();
        stay.name = fmt::trim(_name.getText());
        stay.nightPrice = getCents(_price);
        stay.note = fmt::trim(_note.getText());
        if (stay.name.isEmpty())
            showError(tr("errName"));
        else if (!_store.save(stay))
            showDatabaseError();
        else
        {
            if (id == 0)
                clearForm();
            return true;
        }
        return false;
    }

    bool removeItem(td::INT4 id) override { return _store.removeStay(id); }
    td::String deleteInfo() const override { return tr("deleteStayInfo"); }

    void showItem(td::INT4 id) override
    {
        const Stay* stay = findByID(_store.data().stays, id);
        if (!stay)
            return;
        selectCity(stay->cityID);
        _name.setText(stay->name, false);
        setCents(_price, stay->nightPrice);
        _note.setText(stay->note, false);
    }

    void clearForm() override
    {
        _name.setText(td::String(), false);
        _note.setText(td::String(), false);
        setCents(_price, 0);
    }

    void refreshTable() override
    {
        std::vector<TextTable::Row> rows;
        for (const auto& stay : _store.data().stays)
            if (isVisibleCity(stay.cityID))
                rows.push_back({ stay.id, { _store.cityName(stay.cityID), stay.name, fmt::money(stay.nightPrice), stay.note } });
        fillTable(rows);
    }
public:
    ViewStays(PlanStore& store)
    : CityItemsPage(store, { { gui::tr("city"), 140 }, { gui::tr("stay"), 260 }, { gui::tr("nightPrice"), 130, true }, { gui::tr("note"), 320 } })
    , _lblInfo(tr("staysInfo"))
    , _lblName(tr("stayName"))
    , _lblPrice(tr("nightPriceEUR"))
    , _lblNote(tr("note"))
    , _price(td::decimal2)
    , _gl(7, 4)
    {
        limitMoney(_price);
        gui::GridComposer gc(_gl);
        gc.appendRow(_lblInfo, 0);
        gc.appendRow(_lblCity) << _city << _lblName << _name;
        gc.appendRow(_lblPrice) << _price << _lblNote << _note;
        gc.appendRow(_hlButtons, 0);
        gc.appendRow(_showAll, 0);
        gc.appendRow(_hlStatus, 0);
        gc.appendRow(_table, 0);
        setLayout(&_gl);
        clearForm();
        connectToStore();
    }
};
