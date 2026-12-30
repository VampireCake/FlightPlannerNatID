//
//  Glavni prozor: meni, alatna traka i rad s datotekama
//
#pragma once
#include "Csv.h"
#include "DialogCode.h"
#include "DialogSettings.h"
#include "MainView.h"
#include "MenuBar.h"
#include "ToolBar.h"
#include <fo/FileOperations.h>
#include <gui/FileDialog.h>
#include <gui/Window.h>
#include <filesystem>
#include <fstream>

class MainWindow : public gui::Window
{
    enum class DlgID : td::UINT4 { Settings = 100, About, NewPlan, OpenPlan, SavePlan, ExportTrips, ExportTransports, ImportTransports, TripPDF, MapPDF, PasteCode, SaveShared };

    PlanStore _store;           // prije ekrana, jer ga oni koriste
    MenuBar _menuBar;
    ToolBar _toolBar;
    MainView _view;

    // Dodaje nastavak ako ga korisnik nije upisao
    static td::String withExtension(const td::String& fileName, const char* extension)
    {
        const std::string name = fmt::fold(fileName), ext(extension);
        if (name.size() > ext.size() && name.compare(name.size() - ext.size(), ext.size(), ext) == 0)
            return fileName;
        td::String result(fileName);
        result += extension;
        return result;
    }

    // Isti plan se otvara i pri sljedecem pokretanju
    void rememberPlan()
    {
        auto properties = getAppProperties();
        properties->setValue("planFile", _store.fileName());
        properties->save();
    }

    // Vlastiti plan korisnika; pri prvom pokretanju se pravi prazan
    void openStandardPlan()
    {
        const td::String name = PlanStore::defaultFileName("plan.db");
        const bool ok = PlanStore::exists(name) ? _store.openPlan(name)
                                                : _store.createPlan(gui::getResFileName(":emptyPlan"), name);
        reportPlan(ok, name);
    }

    void openLastPlan()
    {
        if (_store.openPlan(getAppProperties()->getValue("planFile", "")))
            rememberPlan();
        else
            openStandardPlan();
    }

    void reportPlan(bool ok, const td::String& fileName)
    {
        if (ok)
            rememberPlan();
        else
            showAlert(tr("errOpenTitle"), draw::join(tr("errOpenInfo"), "\n", fileName));
    }

    // Opis tipa datoteke za dijalog, npr. "Plan putovanja" za "*.db"
    static td::String describeType(const td::String& pattern)
    {
        if (pattern == td::String("*.db"))
            return gui::tr("typePlan");
        return gui::tr(pattern == td::String("*.csv") ? "typeCSV" : "typePDF");
    }

    // Otvara dijalog za snimanje i poziva fn s nazivom datoteke koji sigurno ima trazeni nastavak.
    // Tip se zadaje listom: varijanta show() s jednim nastavkom rusi natGUI na Windowsu.
    void askSave(DlgID dlgID, const char* titleKey, const char* pattern, const char* defaultName,
                 const std::function<void(const td::String&)>& fn)
    {
        const char* extension = pattern + 1;        // "*.db" -> ".db"
        gui::SaveFileDialog::show(this, tr(titleKey), { { describeType(pattern), pattern } }, static_cast<td::UINT4>(dlgID),
                                  [fn, extension](gui::FileDialog* pDlg)
        {
            if (pDlg->getStatus() == gui::FileDialog::Status::OK)
                fn(withExtension(pDlg->getFileName(), extension));
        }, defaultName);
    }

    void askOpen(DlgID dlgID, const char* titleKey, const char* pattern, const std::function<void(const td::String&)>& fn)
    {
        gui::OpenFileDialog::show(this, tr(titleKey), { { describeType(pattern), pattern } }, dlgID, [fn](gui::FileDialog* pDlg)
        {
            if (pDlg->getStatus() == gui::FileDialog::Status::OK)
                fn(pDlg->getFileName());
        }, tr("open"));
    }

    void onPlanAction(td::BYTE actionID)
    {
        switch (actionID)
        {
            case cActNew:
                askSave(DlgID::NewPlan, "planNew", "*.db", "plan.db", [this](const td::String& name)
                {
                    reportPlan(_store.createPlan(gui::getResFileName(":emptyPlan"), name), name);
                    _view.showPage(PageID::Cities);     // prvi korak u novom planu
                });
                break;
            case cActOpen:
                askOpen(DlgID::OpenPlan, "planOpen", "*.db", [this](const td::String& name)
                    { reportPlan(_store.openPlan(name), name); });
                break;
            case cActSaveAs:
                askSave(DlgID::SavePlan, "planSaveAs", "*.db", "plan.db", [this](const td::String& name)
                    { reportPlan(_store.savePlanAs(name), name); });
                break;
            case cActMine:
                openStandardPlan();
                break;
            case cActExample:
            {
                // Izmjene u primjeru se cuvaju; nova kopija se pravi samo ako primjer ne postoji
                const td::String name = PlanStore::defaultFileName("primjer.db");
                reportPlan(PlanStore::exists(name) ? _store.openPlan(name)
                                                   : _store.createPlan(gui::getResFileName(":examplePlan"), name), name);
                _view.showPage(PageID::Trips);
                break;
            }
        }
    }

    void writeCsv(const td::String& fileName, const std::function<void(std::ostream&)>& write)
    {
        std::ofstream file;
        const bool opened = fo::createBinaryFile(file, fileName);
        if (opened)
        {
            write(file);
            file.close();
        }
        showResult(opened && !file.fail(), fileName);
    }

    void showResult(bool ok, const td::String& fileName)
    {
        showAlert(tr(ok ? "fileSaved" : "errSaveFile"), fileName);
    }

    void importCsv(const td::String& fileName)
    {
        std::ifstream file;
        if (!fo::openExistingBinaryFile(file, fileName))
            return showAlert(tr("errOpenTitle"), fileName);
        const CsvImportResult result = csv::readTransports(file);
        td::String info;
        info.format("%d", _store.importTransports(result.rows));
        info = draw::join(tr("importedRows"), " ", info);
        if (!result.badLines.empty())
        {
            info = draw::join(info, "\n", tr("importBadLines"));
            for (size_t i = 0; i < result.badLines.size() && i < 10; ++i)
            {
                td::String line;
                line.format(" %d", result.badLines[i]);
                info += line;
            }
        }
        showAlert(tr("importTransports"), info);
        _view.showPage(PageID::Transports);
    }

    // natGUI moze sam dodati nastavak .pdf; u tom slucaju se datoteka vraca na izabrani naziv
    void writePDF(const td::String& fileName, const std::function<bool(const td::String&)>& save)
    {
        namespace fs = std::filesystem;
        const auto path = [](const td::String& name) { return fs::path(reinterpret_cast<const char8_t*>(name.c_str())); };
        std::error_code error;
        fs::remove(path(fileName), error);
        const bool saved = save(fileName);
        td::String doubled(fileName);
        doubled += ".pdf";
        if (!fs::exists(path(fileName), error) && fs::exists(path(doubled), error))
            fs::rename(path(doubled), path(fileName), error);
        showResult(saved && fs::exists(path(fileName), error), fileName);
    }

    void saveTripPDF()
    {
        if (!_store.selectedTrip())
            return showAlert(tr("tripPDF"), tr("noTripSelected"));
        _view.showPage(PageID::Trips);
        askSave(DlgID::TripPDF, "tripPDF", "*.pdf", "putovanje.pdf", [this](const td::String& name)
            { writePDF(name, [this](const td::String& file) { return _view.saveTripPDF(file); }); });
    }

    void onExchangeAction(td::BYTE actionID)
    {
        switch (actionID)
        {
            case cActTripPDF:
                saveTripPDF();
                break;
            case cActMapPDF:
                _view.showPage(PageID::Map);
                askSave(DlgID::MapPDF, "mapPDF", "*.pdf", "karta.pdf", [this](const td::String& name)
                    { writePDF(name, [this](const td::String& file) { return _view.saveMapPDF(file); }); });
                break;
            case cActExportTrips:
                askSave(DlgID::ExportTrips, "exportTrips", "*.csv", "putovanja.csv", [this](const td::String& name)
                    { writeCsv(name, [this](std::ostream& out) { csv::writeTrips(out, _store.trips(), gui::tr); }); });
                break;
            case cActExportTransports:
                askSave(DlgID::ExportTransports, "exportTransports", "*.csv", "prevoz.csv", [this](const td::String& name)
                    { writeCsv(name, [this](std::ostream& out) { csv::writeTransports(out, _store.data()); }); });
                break;
            case cActImportTransports:
                askOpen(DlgID::ImportTransports, "importTransports", "*.csv", [this](const td::String& name) { importCsv(name); });
                break;
            case cActCopyPlan:
                copyCode(_store.planCode());
                break;
            case cActCopyTrip:
                copyCode(_store.tripCode());
                break;
            case cActPasteCode:
                showPasteCode();
                break;
        }
    }

    void copyCode(const td::String& code)
    {
        if (code.isEmpty())
            return showAlert(tr("copyTrip"), tr("noTripSelected"));
        copyToClipboard(code);
        td::String length;
        length.format(" %d", static_cast<int>(code.length()));
        showAlert(tr("codeCopied"), draw::join(tr("codeCopiedInfo"), "", length));
    }

    void savePlanFromCode(const SharedPlan& plan)
    {
        td::String defaultName = cleanFileName(plan.name);
        defaultName += ".db";
        askSave(DlgID::SaveShared, "pasteCodeSave", "*.db", defaultName.c_str(), [this, plan](const td::String& name)
        {
            reportPlan(_store.createFromCode(gui::getResFileName(":emptyPlan"), name, plan), name);
            _view.showPage(PageID::Trips);
        });
    }

    // Naziv plana stize od druge osobe, pa u njemu ne smije ostati znak koji naziv datoteke ne dozvoljava
    static td::String cleanFileName(const td::String& name)
    {
        std::string text = name.c_str();
        for (char& c : text)
            if (static_cast<unsigned char>(c) < 32 || std::string("\\/:*?\"<>|").find(c) != std::string::npos)
                c = ' ';
        text = fmt::trim(text);
        return td::String(text.empty() ? "plan" : text.c_str());
    }

    // Ako je dijalog vec otvoren, samo se prebaci na njega
    bool isDialogOpen(DlgID dlgID)
    {
        auto* pDlg = getAttachedWindow(static_cast<td::UINT4>(dlgID));
        if (pDlg)
            pDlg->setFocus();
        return pDlg != nullptr;
    }

    void showSettings()
    {
        if (isDialogOpen(DlgID::Settings))
            return;
        auto* pDlg = new DialogSettings(this, _toolBar, static_cast<td::UINT4>(DlgID::Settings));
        pDlg->keepOnTopOfParent();
        pDlg->open();
    }

    void showPasteCode()
    {
        if (isDialogOpen(DlgID::PasteCode))
            return;
        auto* pDlg = new DialogCode(this, static_cast<td::UINT4>(DlgID::PasteCode));
        pDlg->keepOnTopOfParent();
        pDlg->open();
    }

    bool onClick(gui::Dialog* pDlg, td::UINT4 dlgID) override
    {
        const bool accepted = pDlg->getClickedButtonID() == gui::Dialog::Button::ID::OK;
        if (dlgID == static_cast<td::UINT4>(DlgID::PasteCode))
        {
            SharedPlan plan;
            if (accepted && static_cast<DialogCode*>(pDlg)->readPlan(plan))
                savePlanFromCode(plan);
            return true;
        }
        if (dlgID != static_cast<td::UINT4>(DlgID::Settings))
            return false;
        if (!accepted)
            return true;
        const ViewSettings& settings = static_cast<DialogSettings*>(pDlg)->settings();
        _store.setHomeCity(settings.homeCity());
        if (settings.isLanguageChanged())
            gui::Alert::showYesNoQuestion(tr("restartTitle"), tr("restartInfo"), tr("restartYes"), tr("restartNo"), [](gui::Alert::Answer answer)
            {
                if (answer == gui::Alert::Answer::Yes)
                    gui::getApplication()->restart();
            });
        return true;
    }

    // Izmjene su vec u bazi, pa se prozor moze odmah zatvoriti
    bool shouldClose() override { return true; }

    bool onActionItem(gui::ActionItemDescriptor& aiDesc) override
    {
        const auto [menuID, firstSubMenuID, lastSubMenuID, actionID] = aiDesc.getIDs();
        switch (menuID)
        {
            case cMenuApp:
                if (actionID == cActSettings)
                    showSettings();
                return true;
            case cMenuPlan:
                onPlanAction(actionID);
                return true;
            case cMenuView:
                if (actionID >= 1 && actionID <= static_cast<int>(PageID::Count))
                    _view.showPage(static_cast<PageID>(actionID - 1));
                return true;
            case cMenuExchange:
                onExchangeAction(actionID);
                return true;
            case cMenuHelp:
                if (actionID == cActGuide)
                    _view.showPage(PageID::Guide);
                else
                    gui::getApplication()->showDefaultAbout(static_cast<td::UINT4>(DlgID::About), tr("about"));
                return true;
        }
        return false;
    }
public:
    MainWindow()
    : gui::Window(gui::Size(1400, 840))
    , _view(_store, [this]() { saveTripPDF(); })
    {
        _store.setHomeCity(getAppProperties()->getValue("homeCity", "Sarajevo"));
        setTitle(tr("appTitle"));
        _menuBar.setAsMain(this);
        setToolBar(_toolBar);
        setCentralView(&_view);
        openLastPlan();
        _view.applyFilter();
        if (!_store.data().cities.empty())
            _view.showPage(PageID::Trips);
    }
};
