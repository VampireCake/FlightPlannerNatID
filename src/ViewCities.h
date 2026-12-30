//
//  Gradovi koje korisnik razmatra
//
#pragma once
#include "Page.h"

class ViewCities : public EditPage
{
    gui::Label _lblCatalog, _lblName, _lblCountry, _lblPrice, _lblLat, _lblLon, _lblNote;
    gui::ComboBox _catalog;
    gui::LineEdit _name, _country, _note;
    gui::NumericEdit _price, _lat, _lon;
    gui::CheckBox _showPosition;
    StepBar _steps;
    gui::GridLayout _gl;
    bool _lastHadPosition = true;
    std::vector<td::String> _catalogNames;

    // Drzava i koordinate se uzimaju iz kataloga ako grad postoji u njemu
    void fillFromCatalog()
    {
        const City found = _store.cityFromCatalog(fmt::trim(_name.getText()));
        if (!found.hasPosition)
            return;
        _country.setText(found.country, false);
        _lat.setValue(td::Decimal4(found.lat));
        _lon.setValue(td::Decimal4(found.lon));
    }

    // Koordinate se same popune iz kataloga, pa ih vecina korisnika ne treba vidjeti
    void updatePositionRow()
    {
        const bool visible = _showPosition.isChecked();
        _lblLat.setVisible(visible, false);
        _lat.setVisible(visible, false);
        _lblLon.setVisible(visible, false);
        _lon.setVisible(visible, true);
    }

    td::String addedInfo() const override { return tr(_lastHadPosition ? "statusAdded" : "statusNoPosition"); }

    // Npr. "Spremno, kombinacija: 6" ili "Nedostaje povratak"
    td::String describe(const CityStatus& status) const
    {
        if (status.outbounds == 0 && status.returns == 0)
            return tr("cityNoTransport");
        if (status.outbounds == 0)
            return tr("cityNoOutbound");
        if (status.returns == 0)
            return tr("cityNoReturn");
        if (status.combinations == 0)
            return tr("cityWrongDates");
        const td::String text = draw::join(tr("cityReady"), " ", number(status.combinations));
        return status.hasNightPrice ? text : draw::join(text, ", ", tr("cityNoPrice"));
    }

    bool saveForm(td::INT4 id) override
    {
        City city;
        city.id = id;
        city.name = fmt::trim(_name.getText());
        city.country = fmt::trim(_country.getText());
        city.note = fmt::trim(_note.getText());
        city.nightPrice = getCents(_price);
        city.lat = _lat.getValue().toNumber<double>();
        city.lon = _lon.getValue().toNumber<double>();
        city.hasPosition = city.lat != 0 || city.lon != 0;
        if (city.name.isEmpty())
        {
            showError(tr("errName"));
            return false;
        }
        for (const auto& other : _store.data().cities)
            if (other.id != id && fmt::fold(other.name) == fmt::fold(city.name))
            {
                showError(tr("errCityExists"));
                return false;
            }
        if (!city.hasPosition)
        {
            const City found = _store.cityFromCatalog(city.name);
            city.lat = found.lat;
            city.lon = found.lon;
            city.hasPosition = found.hasPosition;
            if (city.country.isEmpty())
                city.country = found.country;
        }
        if (!_store.save(city))
        {
            showDatabaseError();
            return false;
        }
        _lastHadPosition = city.hasPosition;
        if (id == 0)
        {
            clearForm();
            _store.setCurrentCity(city.id);     // novi grad je odmah izabran i u Prevozu
        }
        return true;
    }

    bool removeItem(td::INT4 id) override { return _store.removeCity(id); }
    td::String deleteInfo() const override { return tr("deleteCityInfo"); }

    void showItem(td::INT4 id) override
    {
        const City* city = _store.city(id);
        if (!city)
            return;
        _store.setCurrentCity(id);
        _name.setText(city->name, false);
        _country.setText(city->country, false);
        _note.setText(city->note, false);
        setCents(_price, city->nightPrice);
        _lat.setValue(td::Decimal4(city->lat));
        _lon.setValue(td::Decimal4(city->lon));
    }

    void clearForm() override
    {
        _catalog.selectIndex(0, false);
        for (gui::LineEdit* edit : { &_name, &_country, &_note })
            edit->setText(td::String(), false);
        setCents(_price, 0);
        _lat.setValue(td::Decimal4(0.0));
        _lon.setValue(td::Decimal4(0.0));
    }

    void refresh()
    {
        const PlanData& data = _store.data();
        std::vector<TextTable::Row> rows;
        for (const City& city : data.cities)
            rows.push_back({ city.id, { city.name, city.country, city.nightPrice > 0 ? fmt::money(city.nightPrice) : td::String("-"),
                                        describe(TripPlanner::cityStatus(data, city)), city.note } });
        fillTable(rows);
        markCurrentCity();
    }

    // Otvoren grad prati grad izabran na bilo kojem ekranu; unos novog se ne prekida
    void markCurrentCity()
    {
        const td::INT4 id = _store.currentCity();
        if (_editID == 0 || _editID == id)
            return;
        _table.selectID(id);
        setEditID(id);
        showItem(id);
    }
public:
    ViewCities(PlanStore& store, const ShowPage& showPage)
    : EditPage(store, { { gui::tr("city"), 170 }, { gui::tr("country"), 80 }, { gui::tr("nightPrice"), 130, true },
                        { gui::tr("cityStatus"), 330, false, gui::tr("cityStatusTT") }, { gui::tr("note"), 260 } })
    , _lblCatalog(tr("fromCatalog"))
    , _lblName(tr("city"))
    , _lblCountry(tr("country"))
    , _lblPrice(tr("nightPriceEUR"))
    , _lblLat(tr("latitude"))
    , _lblLon(tr("longitude"))
    , _lblNote(tr("note"))
    , _price(td::decimal2)
    , _lat(td::decimal4)
    , _lon(td::decimal4)
    , _showPosition(tr("showPosition"))
    , _steps(store, PageID::Cities, showPage)
    , _gl(8, 6)
    {
        limitMoney(_price);
        _price.setToolTip(tr("nightPriceTT"));
        _lat.setMinValue(-90);
        _lat.setMaxValue(90);
        _lon.setMinValue(-180);
        _lon.setMaxValue(180);
        _catalog.addItem(tr("chooseCity"));
        for (const auto& place : _store.catalog().places())
            if (!place.isAirport)
            {
                _catalogNames.push_back(place.name);
                _catalog.addItem(draw::join(place.name, ", ", place.country));
            }
        _catalog.selectIndex(0, false);
        _catalog.onChangedSelection([this]()
        {
            const int pos = _catalog.getSelectedIndex() - 1;
            if (pos < 0 || pos >= static_cast<int>(_catalogNames.size()))
                return;
            _name.setText(_catalogNames[pos], false);
            fillFromCatalog();
        });
        _name.onFinishEdit([this]()
        {
            if (_lat.getValue().toNumber<double>() == 0 && _lon.getValue().toNumber<double>() == 0)
                fillFromCatalog();
        });

        gui::GridComposer gc(_gl);
        gc.appendRow(_steps, 0);
        gc.appendRow(_lblCatalog) << _catalog << _lblName << _name << _lblCountry << _country;
        gc.appendRow(_lblPrice) << _price << _lblNote;
        gc.appendCol(_note, 0);
        gc.appendRow(_showPosition, 0);
        gc.appendRow(_lblLat) << _lat << _lblLon << _lon;
        gc.appendRow(_hlButtons, 0);
        gc.appendRow(_hlStatus, 0);
        gc.appendRow(_table, 0);
        setLayout(&_gl);

        _showPosition.setChecked(false, false);
        _showPosition.onClick([this]() { updatePositionRow(); });
        updatePositionRow();
        clearForm();
        _store.addListener([this](PlanStore::Change change)
        {
            if (change == PlanStore::Change::Data)
                refresh();
            else if (change == PlanStore::Change::City)
                markCurrentCity();
        });
    }
};
