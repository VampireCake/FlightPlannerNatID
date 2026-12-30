//
//  ID-evi menija i alatne trake
//
#pragma once
#include <td/Types.h>

constexpr td::BYTE cMenuApp = 10;
constexpr td::BYTE cMenuPlan = 20;
constexpr td::BYTE cMenuView = 30;
constexpr td::BYTE cMenuExchange = 40;
constexpr td::BYTE cMenuHelp = 50;

constexpr td::BYTE cActSettings = 10;

constexpr td::BYTE cActNew = 10;
constexpr td::BYTE cActOpen = 20;
constexpr td::BYTE cActSaveAs = 30;
constexpr td::BYTE cActExample = 40;
constexpr td::BYTE cActMine = 50;

// Ekrani: actionID u meniju "Prikaz" je redni broj ekrana + 1
enum class PageID : int { Trips = 0, Cities, Transports, Stays, Transfers, Map, Calendar, Guide, Count };

constexpr td::BYTE cActExportTransports = 10;
constexpr td::BYTE cActImportTransports = 20;
constexpr td::BYTE cActExportTrips = 30;
constexpr td::BYTE cActTripPDF = 40;
constexpr td::BYTE cActMapPDF = 50;
constexpr td::BYTE cActCopyPlan = 60;
constexpr td::BYTE cActCopyTrip = 70;
constexpr td::BYTE cActPasteCode = 80;

constexpr td::BYTE cActGuide = 10;
constexpr td::BYTE cActAbout = 20;
