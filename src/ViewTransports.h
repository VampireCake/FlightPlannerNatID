//
//  Polazne i povratne opcije prevoza za svaki grad. Polazak i povratak se mogu unijeti odjednom.
//
#pragma once
#include "CityItemsPage.h"

class ViewTransports : public CityItemsPage
{
    gui::Label _lblDirection, _lblKind, _lblOrigin, _lblDestination, _lblDate, _lblPrice, _lblExtra, _lblNote;
    gui::ComboBox _direction, _kind;
    gui::LineEdit _origin, _destination, _note;
    gui::DateEdit _date;
    gui::NumericEdit _price, _extra;
    gui::CheckBox _withReturn;
    gui::Label _lblReturnDate, _lblReturnPrice, _lblReturnExtra;
    gui::DateEdit _returnDate;
    gui::NumericEdit _returnPrice, _returnExtra;
    StepBar _steps;
    gui::GridLayout _gl;

    Direction direction() const { return static_cast<Direction>(_direction.getSelectedIndex()); }

    // Predlaze polaziste i odrediste, da se isti nazivi ne kucaju vise puta
    void suggestPlaces()
    {
        const td::String city = _store.cityName(_city.selectedID());
        const bool isReturn = direction() == Direction::Return;
        _origin.setText(isReturn ? city : _store.homeCity(), false);
        _destination.setText(isReturn ? _store.homeCity() : city, false);
    }

    void onCityChanged() override { suggestPlaces(); }

    // Povratak se dodaje samo uz novi polazak; izmjena se uvijek odnosi na jedan zapis
    bool canAddReturn() const { return _editID == 0 && direction() == Direction::Outbound; }

    void updateReturnFields()
    {
        _withReturn.enable(canAddReturn());
        const bool enabled = canAddReturn() && _withReturn.isChecked();
        _returnDate.enable(enabled);
        _returnPrice.enable(enabled);
        _returnExtra.enable(enabled);
    }

    void onEditChanged() override { updateReturnFields(); }

    td::String addedInfo() const override
    {
        return tr(direction() == Direction::Outbound && _withReturn.isChecked() ? "statusAddedBoth" : "statusAdded");
    }

    // Vraca kljuc poruke o gresci ili nullptr ako je zapis ispravan
    const char* check(const Transport& t) const
    {
        if (t.origin.isEmpty() || t.destination.isEmpty())
            return "errPlaces";
        if (!fmt::isSet(t.date))
            return "errDate";
        if (t.price <= 0)
            return "errPrice";
        if (_store.hasSame(t))
            return "errDuplicate";
        return nullptr;
    }

    bool saveForm(td::INT4 id) override
    {
        if (!checkCity())
            return false;
        Transport t;
        t.id = id;
        t.cityID = _city.selectedID();
        t.direction = direction();
        t.kind = static_cast<TransportKind>(_kind.getSelectedIndex());
        t.origin = fmt::trim(_origin.getText());
        t.destination = fmt::trim(_destination.getText());
        t.date = _date.getValue();
        t.price = getCents(_price);
        t.extra = getCents(_extra);
        t.note = fmt::trim(_note.getText());
        const char* error = check(t);
        // Dodaj s formom postojeceg zapisa pravi kopiju jednog reda, bez povratka
        const bool withReturn = canAddReturn() && _withReturn.isChecked();
        Transport back = t;
        if (withReturn)
        {
            back.direction = Direction::Return;
            back.origin = t.destination;
            back.destination = t.origin;
            back.date = _returnDate.getValue();
            back.price = getCents(_returnPrice);
            back.extra = getCents(_returnExtra);
            if (!error)
                error = check(back);
            if (!error && back.date < t.date)
                error = "errReturnDate";
        }
        if (error)
        {
            showError(tr(error));
            return false;
        }
        if (withReturn ? _store.save(t, back) : _store.save(t))
            return true;
        showDatabaseError();
        return false;
    }

    bool removeItem(td::INT4 id) override { return _store.removeTransport(id); }

    void showItem(td::INT4 id) override
    {
        const Transport* t = findByID(_store.data().transports, id);
        if (!t)
            return;
        selectCity(t->cityID);
        _direction.selectIndex(static_cast<int>(t->direction), false);
        _kind.selectIndex(static_cast<int>(t->kind), false);
        _origin.setText(t->origin, false);
        _destination.setText(t->destination, false);
        _date.setValue(t->date);
        setCents(_price, t->price);
        setCents(_extra, t->extra);
        _note.setText(t->note, false);
    }

    void clearForm() override
    {
        setCents(_price, 0);
        setCents(_extra, 0);
        setCents(_returnPrice, 0);
        setCents(_returnExtra, 0);
        _note.setText(td::String(), false);
        _direction.selectIndex(static_cast<int>(Direction::Outbound), false);
        suggestPlaces();
        updateReturnFields();
    }

    void refreshTable() override
    {
        std::vector<TextTable::Row> rows;
        for (const auto& t : _store.data().transports)
            if (isVisibleCity(t.cityID))
                rows.push_back({ t.id, { _store.cityName(t.cityID), tr(t.direction == Direction::Outbound ? "outbound" : "return"),
                                         fmt::date(t.date), TripPainter::kindName(t.kind), t.origin, t.destination,
                                         fmt::money(t.price), fmt::money(t.extra), fmt::money(t.total()), t.note } });
        fillTable(rows);
    }
public:
    ViewTransports(PlanStore& store, const ShowPage& showPage)
    : CityItemsPage(store, { { gui::tr("city"), 120 }, { gui::tr("direction"), 90 }, { gui::tr("date"), 95 }, { gui::tr("kind"), 90 },
                             { gui::tr("colFrom"), 150 }, { gui::tr("colTo"), 150 }, { gui::tr("ticket"), 100, true },
                             { gui::tr("extra"), 100, true }, { gui::tr("total"), 100, true }, { gui::tr("note"), 180 } })
    , _lblDirection(tr("direction"))
    , _lblKind(tr("kind"))
    , _lblOrigin(tr("placeFrom"))
    , _lblDestination(tr("placeTo"))
    , _lblDate(tr("dateFormat"))
    , _lblPrice(tr("ticketEUR"))
    , _lblExtra(tr("extraEUR"))
    , _lblNote(tr("note"))
    , _price(td::decimal2)
    , _extra(td::decimal2)
    , _withReturn(tr("withReturn"))
    , _lblReturnDate(tr("returnDate"))
    , _lblReturnPrice(tr("returnTicket"))
    , _lblReturnExtra(tr("returnExtra"))
    , _returnPrice(td::decimal2)
    , _returnExtra(td::decimal2)
    , _steps(store, PageID::Transports, showPage)
    , _gl(10, 6)
    {
        fillCombo(_direction, { "outbound", "return" });
        fillCombo(_kind, { "plane", "bus", "train", "ship", "other" });
        _origin.setToolTip(tr("routePlaceTT"));
        _destination.setToolTip(tr("routePlaceTT"));
        _extra.setToolTip(tr("extraTT"));
        for (gui::NumericEdit* edit : { &_price, &_extra, &_returnPrice, &_returnExtra })
            limitMoney(*edit);
        gui::DateEdit::putLeadingZeros(true);
        td::Date today(true);
        _date.setValue(today);
        _returnDate.setValue(today + 3);
        // Povratak ne moze biti prije polaska, pa se pomjera zajedno s njim
        _date.onChangedValue([this]()
        {
            td::Date date = _date.getValue();
            if (fmt::isSet(date) && _returnDate.getValue() < date)
                _returnDate.setValue(date + 3);
        });
        _withReturn.setChecked(true, false);
        _withReturn.onClick([this]() { updateReturnFields(); });
        _direction.onChangedSelection([this]()
        {
            // Povratak obicno ide istom rutom u suprotnom smjeru
            const td::String origin = _origin.getText(), destination = _destination.getText();
            _origin.setText(destination, false);
            _destination.setText(origin, false);
            updateReturnFields();
        });

        gui::GridComposer gc(_gl);
        gc.appendRow(_steps, 0);
        gc.appendRow(_lblCity) << _city << _lblDirection << _direction << _lblKind << _kind;
        gc.appendRow(_lblOrigin) << _origin << _lblDestination << _destination << _lblDate << _date;
        gc.appendRow(_lblPrice) << _price << _lblExtra << _extra << _lblNote << _note;
        gc.appendRow(_withReturn, 0);
        gc.appendRow(_lblReturnPrice) << _returnPrice << _lblReturnExtra << _returnExtra << _lblReturnDate << _returnDate;
        gc.appendRow(_hlButtons, 0);
        gc.appendRow(_showAll, 0);
        gc.appendRow(_hlStatus, 0);
        gc.appendRow(_table, 0);
        setLayout(&_gl);
        connectToStore();
        updateReturnFields();
    }
};
