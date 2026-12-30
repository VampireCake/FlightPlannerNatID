//
//  Zajednicki dijelovi ekrana: poruka na dnu, izbor grada i ekran za unos zapisa.
//
#pragma once
#include "Format.h"
#include "MenuIDs.h"
#include "PlanStore.h"
#include "TextTable.h"
#include "TripPainter.h"
#include <gui/Alert.h>
#include <gui/Button.h>
#include <gui/CheckBox.h>
#include <gui/ComboBox.h>
#include <gui/DateEdit.h>
#include <gui/GridComposer.h>
#include <gui/GridLayout.h>
#include <gui/HorizontalLayout.h>
#include <gui/Label.h>
#include <gui/LineEdit.h>
#include <gui/NumericEdit.h>
#include <gui/View.h>
#include <cmath>

// Lista gradova koja pamti ID svakog grada
class CityCombo : public gui::ComboBox
{
    std::vector<td::INT4> _ids;
    bool _filling = false;
public:
    // Ako firstItem nije prazan, dodaje se kao prva stavka s ID-em 0
    void fill(const std::vector<City>& cities, const td::String& firstItem = "")
    {
        const td::INT4 old = selectedID();
        _filling = true;
        clean();
        _ids.clear();
        if (!firstItem.isEmpty())
        {
            addItem(firstItem);
            _ids.push_back(0);
        }
        for (const auto& city : cities)
        {
            addItem(city.name);
            _ids.push_back(city.id);
        }
        if (!_ids.empty())
        {
            selectIndex(0, false);
            selectID(old);
        }
        _filling = false;
    }

    // Samo izbor korisnika: GTK javlja promjenu i dok se lista ponovo puni
    void onUserSelection(const std::function<void()>& fn)
    {
        onChangedSelection([this, fn]()
        {
            if (!_filling)
                fn();
        });
    }

    td::INT4 selectedID() const
    {
        const int pos = getSelectedIndex();
        return pos >= 0 && pos < static_cast<int>(_ids.size()) ? _ids[pos] : 0;
    }

    void selectID(td::INT4 id)
    {
        for (size_t i = 0; i < _ids.size(); ++i)
            if (_ids[i] == id)
                selectIndex(static_cast<int>(i), false);
    }
};

// Prelazak na drugi ekran; funkciju daje MainView
using ShowPage = std::function<void(PageID)>;

// Red na vrhu ekrana: sta je sljedeci korak i dugme koje vodi na pravi ekran
class StepBar : public gui::HorizontalLayout
{
    gui::Label _text;
    gui::Button _btnOpen;
    PageID _self;
    PageID _target = PageID::Cities;
public:
    StepBar(PlanStore& store, PageID self, const ShowPage& showPage)
    : gui::HorizontalLayout(2)
    , _text(" ")
    , _btnOpen(" ")
    , _self(self)
    {
        _text.setBold();
        _text.setResizable();
        _btnOpen.setSizeLimits(170, gui::Control::Limit::UseAsMin);
        *this << _text << _btnOpen;
        _btnOpen.onClick([this, showPage]() { showPage(_target); });
        refresh(store.nextStep());
        store.addListener([this, &store](PlanStore::Change change)
        {
            if (change == PlanStore::Change::Data)
                refresh(store.nextStep());
        });
    }

    void refresh(NextStep step)
    {
        static const char* const texts[] = { "step1", "step2", "step3" };
        static const char* const titles[] = { "openCities", "openTransport", "openTrips" };
        static const PageID pages[] = { PageID::Cities, PageID::Transports, PageID::Trips };
        const int pos = static_cast<int>(step);
        _target = pages[pos];
        _text.setTitle(gui::tr(texts[pos]));
        _btnOpen.setTitle(gui::tr(titles[pos]));
        _btnOpen.enable(_target != _self);
    }
};

class Page : public gui::View
{
protected:
    PlanStore& _store;
    gui::Label _status;
    gui::HorizontalLayout _hlStatus;    // poruka zauzima cijeli red, odmah iznad tabele

    explicit Page(PlanStore& store)
    : _store(store)
    , _status(" ")
    , _hlStatus(1)
    {
        _status.setBold();
        _status.setResizable();
        _hlStatus << _status;
    }

    // Znak ispred poruke, jer natID boju teksta moze samo dodati, ne i zamijeniti
    void showInfo(const td::String& text) { _status.setTitle(draw::join("\xE2\x9C\x93", " ", text)); }
    void showError(const td::String& text) { _status.setTitle(draw::join("\xE2\x9A\xA0", " ", text)); }
    void clearStatus() { _status.setTitle(" "); }

    // Greska baze je ozbiljna, pa ide u poseban prozor zajedno s opisom iz SQLite-a
    void showDatabaseError()
    {
        showError(tr("errDatabase"));
        gui::Alert::show(tr("errDatabase"), _store.databaseError());
    }

    static void fillCombo(gui::ComboBox& combo, const std::initializer_list<const char*>& keys)
    {
        for (const char* key : keys)
            combo.addItem(gui::tr(key));
        combo.selectIndex(0, false);
    }

    static Cents getCents(const gui::NumericEdit& edit)
    {
        const double value = edit.getValue().toNumber<double>();
        return std::isfinite(value) ? static_cast<Cents>(std::llround(value * 100)) : 0;
    }

    static void setCents(gui::NumericEdit& edit, Cents cents)
    {
        edit.setValue(td::Decimal2(cents / 100.0));
    }

    static void limitMoney(gui::NumericEdit& edit)
    {
        edit.setMinValue(0);
        edit.setMaxValue(cMaxAmount / 100);
    }

    static td::INT4 getInt(const gui::NumericEdit& edit)
    {
        return edit.getValue().i4Val();
    }

    static td::String number(int value)
    {
        td::String text;
        text.format("%d", value);
        return text;
    }
};

// Forma iznad tabele: dodavanje, izmjena i brisanje rade isto na svim ekranima za unos
class EditPage : public Page
{
protected:
    TextTable _table;
    gui::Button _btnAdd;
    gui::Button _btnUpdate;
    gui::Button _btnDelete;
    gui::Button _btnClear;
    gui::HorizontalLayout _hlButtons;
    td::INT4 _editID = 0;       // zapis koji je trenutno u formi, 0 = novi

    // Cita formu i snima zapis; id == 0 znaci dodavanje. Greske prijavljuje sam ekran.
    virtual bool saveForm(td::INT4 id) = 0;
    virtual bool removeItem(td::INT4 id) = 0;
    virtual void showItem(td::INT4 id) = 0;
    virtual void clearForm() = 0;
    virtual td::String deleteInfo() const { return tr("deleteInfo"); }
    virtual td::String addedInfo() const { return tr("statusAdded"); }
    // Poziva se kad forma predje s novog zapisa na postojeci ili obrnuto
    virtual void onEditChanged() {}

    void setEditID(td::INT4 id)
    {
        _editID = id;
        _btnUpdate.enable(id != 0);
        _btnDelete.enable(id != 0);
        if (id == 0)
            _table.selectID(0);
        onEditChanged();
    }

    // Jedan red je uvijek oznacen, pa prvi red (ID 0) znaci "novi zapis": oznaka i forma se tako uvijek slazu
    void fillTable(std::vector<TextTable::Row> rows)
    {
        rows.insert(rows.begin(), { 0, { tr("newRow") } });
        _table.fill(rows);
        for (const auto& row : rows)
            if (row.id == _editID)
                return _table.selectID(_editID);
        setEditID(0);
    }

    EditPage(PlanStore& store, const std::vector<TextTable::Col>& cols)
    : Page(store)
    , _table(cols)
    , _btnAdd(tr("btnAdd"), tr("btnAddTT"))
    , _btnUpdate(tr("btnUpdate"), tr("btnUpdateTT"))
    , _btnDelete(tr("btnDelete"), tr("btnDeleteTT"))
    , _btnClear(tr("btnClear"), tr("btnClearTT"))
    , _hlButtons(5)
    {
        _btnAdd.setType(gui::Button::Type::Constructive);
        _btnDelete.setType(gui::Button::Type::Destructive);
        _hlButtons << _btnAdd << _btnUpdate << _btnDelete;
        _hlButtons.appendSpacer();
        _hlButtons << _btnClear;
        setEditID(0);

        _btnAdd.onClick([this]()
        {
            if (saveForm(0))
            {
                setEditID(0);
                showInfo(addedInfo());
            }
        });
        _btnUpdate.onClick([this]()
        {
            if (_editID != 0 && saveForm(_editID))
                showInfo(tr("statusUpdated"));
        });
        _btnDelete.onClick([this]()
        {
            if (_editID == 0)
                return;
            const td::INT4 id = _editID;
            gui::Alert::showYesNoQuestion(tr("deleteTitle"), deleteInfo(), tr("btnDelete"), tr("Cancel"), [this, id](gui::Alert::Answer answer)
            {
                if (answer != gui::Alert::Answer::Yes)
                    return;
                if (removeItem(id))
                {
                    setEditID(0);
                    clearForm();
                    showInfo(tr("statusDeleted"));
                }
                else
                    showDatabaseError();
            });
        });
        _btnClear.onClick([this]()
        {
            setEditID(0);
            clearForm();
            clearStatus();
        });
        // Forma iz prethodnog plana ne smije promijeniti zapis s istim ID-em u novom planu
        _store.addListener([this](PlanStore::Change change)
        {
            if (change != PlanStore::Change::Plan)
                return;
            setEditID(0);
            clearForm();
            clearStatus();
        });
        _table.onSelectedID([this](td::INT4 id)
        {
            setEditID(id);
            if (id == 0)
                clearForm();
            else
                showItem(id);
            clearStatus();
        });
    }
};
