//
//  Ekran za unos zapisa koji pripadaju gradu (prevoz, smjestaj, lokalni prevoz).
//  Tabela prikazuje izabrani grad ili, po zelji, sve gradove.
//
#pragma once
#include "Page.h"

class CityItemsPage : public EditPage
{
protected:
    gui::Label _lblCity;
    CityCombo _city;
    gui::CheckBox _showAll;

    virtual void refreshTable() = 0;
    virtual void onCityChanged() {}

    bool isVisibleCity(td::INT4 cityID) const
    {
        return _showAll.isChecked() || cityID == _city.selectedID();
    }

    // Prelazak na drugi grad: forma i tabela se odnose na njega. Otvoren zapis se zatvara,
    // a ono sto je korisnik vec upisao za novi zapis ostaje.
    void changeCity()
    {
        if (_editID != 0)
        {
            setEditID(0);
            clearForm();
        }
        onCityChanged();
        refreshTable();
    }

    // Grad zapisa koji se otvara u formi postaje izabran i na ostalim ekranima
    void selectCity(td::INT4 cityID)
    {
        _city.selectID(cityID);
        _store.setCurrentCity(cityID);
    }

    // Provjera zajednicka za sve ekrane: bez grada nema unosa
    bool checkCity()
    {
        if (_city.selectedID() != 0)
            return true;
        showError(tr("errNoCity"));
        return false;
    }

    CityItemsPage(PlanStore& store, const std::vector<TextTable::Col>& cols)
    : EditPage(store, cols)
    , _lblCity(tr("city"))
    , _showAll(tr("showAllCities"))
    {
        _city.onUserSelection([this]()
        {
            changeCity();
            _store.setCurrentCity(_city.selectedID());
        });
        _showAll.onClick([this]() { refreshTable(); });
    }

    // Poziva se na kraju konstruktora izvedene klase, kad su sve kontrole spremne
    void connectToStore()
    {
        _store.addListener([this](PlanStore::Change change)
        {
            const td::INT4 oldCity = _city.selectedID();
            if (change == PlanStore::Change::Plan)
                _city.fill({});
            else if (change == PlanStore::Change::City && oldCity != _store.currentCity())
            {
                _city.selectID(_store.currentCity());
                changeCity();
            }
            if (change != PlanStore::Change::Data)
                return;
            _city.fill(_store.data().cities);
            _city.selectID(_store.currentCity());
            if (_city.selectedID() != oldCity)
                onCityChanged();
            refreshTable();
        });
    }
};
