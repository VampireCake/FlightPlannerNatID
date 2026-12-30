//
//  Lokalni prevoz od aerodroma ili stanice do smjestaja: linija, cijena, voznja, cekanje
//
#pragma once
#include "CityItemsPage.h"
#include <algorithm>

class ViewTransfers : public CityItemsPage
{
    gui::Label _lblStation, _lblStay, _lblKind, _lblLine, _lblUse, _lblPrice, _lblTravel, _lblWait, _lblVehicles, _lblNote;
    gui::Label _lblSort, _lblThen;
    gui::LineEdit _station, _line, _note;
    gui::ComboBox _stay, _kind, _use, _sortFirst, _sortSecond;
    gui::NumericEdit _price, _travel, _wait, _vehicles;
    gui::HorizontalLayout _hlSort;
    gui::GridLayout _gl;
    std::vector<td::INT4> _stayIDs;

    void fillStays(td::INT4 selectedStay)
    {
        _stay.clean();
        _stayIDs.assign(1, 0);
        _stay.addItem(tr("anyStay"));
        for (const auto& stay : _store.data().stays)
            if (stay.cityID == _city.selectedID())
            {
                _stay.addItem(stay.name);
                _stayIDs.push_back(stay.id);
            }
        const auto it = std::find(_stayIDs.begin(), _stayIDs.end(), selectedStay);
        _stay.selectIndex(it == _stayIDs.end() ? 0 : static_cast<int>(it - _stayIDs.begin()), false);
    }

    td::INT4 selectedStay() const
    {
        const int pos = _stay.getSelectedIndex();
        return pos >= 0 && pos < static_cast<int>(_stayIDs.size()) ? _stayIDs[pos] : 0;
    }

    void onCityChanged() override
    {
        fillStays(0);
        // Najcesce se unosi prevoz od stanice na koju stize vec unesena polazna opcija
        td::String station;
        for (const auto& t : _store.data().transports)
            if (t.cityID == _city.selectedID() && t.direction == Direction::Outbound)
            {
                station = t.destination;
                break;
            }
        _station.setText(station, false);
    }

    bool saveForm(td::INT4 id) override
    {
        if (!checkCity())
            return false;
        Transfer t;
        t.id = id;
        t.cityID = _city.selectedID();
        t.stayID = selectedStay();
        t.use = static_cast<TransferUse>(_use.getSelectedIndex());
        t.kind = static_cast<TransferKind>(_kind.getSelectedIndex());
        t.station = fmt::trim(_station.getText());
        t.line = fmt::trim(_line.getText());
        t.price = getCents(_price);
        t.travelMinutes = getInt(_travel);
        t.waitMinutes = getInt(_wait);
        t.vehicles = t.kind == TransferKind::Walk ? 0 : getInt(_vehicles);
        t.note = fmt::trim(_note.getText());
        if (t.travelMinutes <= 0)
            showError(tr("errMinutes"));
        else if (!_store.save(t))
            showDatabaseError();
        else
            return true;
        return false;
    }

    bool removeItem(td::INT4 id) override { return _store.removeTransfer(id); }

    void showItem(td::INT4 id) override
    {
        const Transfer* t = findByID(_store.data().transfers, id);
        if (!t)
            return;
        selectCity(t->cityID);
        fillStays(t->stayID);
        _use.selectIndex(static_cast<int>(t->use), false);
        _kind.selectIndex(static_cast<int>(t->kind), false);
        _station.setText(t->station, false);
        _line.setText(t->line, false);
        setCents(_price, t->price);
        _travel.setValue(t->travelMinutes);
        _wait.setValue(t->waitMinutes);
        _vehicles.setValue(t->vehicles);
        _note.setText(t->note, false);
    }

    void clearForm() override
    {
        _line.setText(td::String(), false);
        _note.setText(td::String(), false);
        setCents(_price, 0);
        _travel.setValue(td::INT4(30));
        _wait.setValue(td::INT4(10));
        _vehicles.setValue(td::INT4(1));
    }

    void refreshTable() override
    {
        std::vector<Transfer> items;
        for (const auto& t : _store.data().transfers)
            if (isVisibleCity(t.cityID))
                items.push_back(t);
        const auto first = static_cast<TransferSort>(_sortFirst.getSelectedIndex());
        const auto second = static_cast<TransferSort>(_sortSecond.getSelectedIndex());
        std::stable_sort(items.begin(), items.end(), [first, second](const Transfer& a, const Transfer& b)
            { return TripPlanner::transferLess(a, b, first, second); });

        static const char* const uses[cTransferUses] = { "useBoth", "useArrival", "useDeparture" };
        std::vector<TextTable::Row> rows;
        for (const auto& t : items)
        {
            const Stay* stay = findByID(_store.data().stays, t.stayID);
            const int use = std::clamp(static_cast<int>(t.use), 0, cTransferUses - 1);
            rows.push_back({ t.id, { _store.cityName(t.cityID), t.station.isEmpty() ? tr("anyStation") : t.station,
                                     stay ? stay->name : tr("anyStay"), TripPainter::kindName(t.kind), t.line, fmt::money(t.price),
                                     fmt::minutes(t.travelMinutes), fmt::minutes(t.waitMinutes), number(t.vehicles), tr(uses[use]), t.note } });
        }
        fillTable(rows);
    }
public:
    ViewTransfers(PlanStore& store)
    : CityItemsPage(store, { { gui::tr("city"), 100 }, { gui::tr("station"), 130 }, { gui::tr("stay"), 150 }, { gui::tr("kind"), 80 },
                             { gui::tr("line"), 120 }, { gui::tr("price"), 90, true }, { gui::tr("travel"), 90, true },
                             { gui::tr("waiting"), 90, true }, { gui::tr("colVehicles"), 90, true }, { gui::tr("useFor"), 110 },
                             { gui::tr("note"), 140 } })
    , _lblStation(tr("station"))
    , _lblStay(tr("stay"))
    , _lblKind(tr("kind"))
    , _lblLine(tr("line"))
    , _lblUse(tr("useFor"))
    , _lblPrice(tr("priceEUR"))
    , _lblTravel(tr("travelMin"))
    , _lblWait(tr("waitMin"))
    , _lblVehicles(tr("colVehicles"))
    , _lblNote(tr("note"))
    , _lblSort(tr("sortFirst"))
    , _lblThen(tr("sortSecond"))
    , _price(td::decimal2)
    , _travel(td::int4)
    , _wait(td::int4)
    , _vehicles(td::int4)
    , _hlSort(6)
    , _gl(8, 6)
    {
        fillCombo(_kind, { "bus", "metro", "tram", "train", "taxi", "walk", "other" });
        fillCombo(_use, { "useBoth", "useArrival", "useDeparture" });
        fillCombo(_sortFirst, { "price", "waiting", "colVehicles" });
        fillCombo(_sortSecond, { "price", "waiting", "colVehicles" });
        _sortSecond.selectIndex(1, false);
        _station.setToolTip(tr("stationTT"));
        _line.setToolTip(tr("lineTT"));
        limitMoney(_price);
        for (gui::NumericEdit* edit : { &_travel, &_wait })
        {
            edit->setMinValue(0);
            edit->setMaxValue(1440);
        }
        _vehicles.setMinValue(0);
        _vehicles.setMaxValue(10);

        // "559 + U7" su dva prevozna sredstva
        _line.onFinishEdit([this]()
        {
            const std::string line(_line.getText().c_str());
            _vehicles.setValue(static_cast<td::INT4>(1 + std::count(line.begin(), line.end(), '+')));
        });
        _sortFirst.onChangedSelection([this]() { refreshTable(); });
        _sortSecond.onChangedSelection([this]() { refreshTable(); });

        _hlSort << _lblSort << _sortFirst << _lblThen << _sortSecond;
        _hlSort.appendSpacer();
        _hlSort << _showAll;

        gui::GridComposer gc(_gl);
        gc.appendRow(_lblCity) << _city << _lblStation << _station << _lblStay << _stay;
        gc.appendRow(_lblKind) << _kind << _lblLine << _line << _lblUse << _use;
        gc.appendRow(_lblPrice) << _price << _lblTravel << _travel << _lblWait << _wait;
        gc.appendRow(_lblVehicles) << _vehicles << _lblNote;
        gc.appendCol(_note, 0);
        gc.appendRow(_hlButtons, 0);
        gc.appendRow(_hlSort, 0);
        gc.appendRow(_hlStatus, 0);
        gc.appendRow(_table, 0);
        setLayout(&_gl);
        clearForm();
        fillStays(0);
        connectToStore();
        // Lista smjestaja se mora osvjeziti i kad se grad nije promijenio
        _store.addListener([this](PlanStore::Change change)
        {
            if (change == PlanStore::Change::Data)
                fillStays(selectedStay());
        });
    }
};
