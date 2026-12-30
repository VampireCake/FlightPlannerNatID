//
//  Pristup SQLite bazi preko natID dataProvider biblioteke (kao u predavanju 04_SQLwCpp).
//
#pragma once
#include "Model.h"
#include <dp/IDatabase.h>
#include <initializer_list>

class Database
{
    dp::IDatabasePtr _db;
    td::String _error;

    bool failed(dp::IStatementPtr& stat);
    td::INT4 nextID(const char* sql);
    // Izvrsava pripremljenu naredbu kao jednu transakciju
    bool run(dp::IStatementPtr& stat);
    // Izvrsava vise naredbi s istim ID-em kao jednu transakciju
    bool executeWithID(const std::initializer_list<const char*>& statements, td::INT4 id);
    bool writeCity(const char* sql, const City& city);
    bool writeTransport(const char* sql, const Transport& transport);
    bool writeStay(const char* sql, const Stay& stay);
    bool writeTransfer(const char* sql, const Transfer& transfer);

    bool loadCities(std::vector<City>& cities);
    bool loadTransports(std::vector<Transport>& transports);
    bool loadStays(std::vector<Stay>& stays);
    bool loadTransfers(std::vector<Transfer>& transfers);
    bool loadFavorites(std::vector<Favorite>& favorites);
public:
    // Ako datoteka nije ispravan plan, ostaje otvorena prethodna baza
    bool open(const td::String& fileName);
    const td::String& getError() const { return _error; }

    bool load(PlanData& data);

    // save: id == 0 dodaje novi zapis (i upisuje mu ID), inace mijenja postojeci
    bool save(City& city);
    bool save(Transport& transport);
    bool save(Stay& stay);
    bool save(Transfer& transfer);

    // Brisanje uklanja i sve sto zavisi od zapisa
    bool removeCity(td::INT4 id);
    bool removeTransport(td::INT4 id);
    bool removeStay(td::INT4 id);
    bool removeTransfer(td::INT4 id);

    bool setFavorite(const Favorite& favorite, bool isFavorite);
};
