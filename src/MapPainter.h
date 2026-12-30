//
//  Karta Evrope: obrisi drzava, gradovi iz plana i linije izabranog putovanja.
//  Avion ide po luku, a autobus, voz i brod po pravoj liniji.
//  Ako je cilj van Evrope, linija izlazi sa karte u smjeru tog dijela svijeta.
//
#pragma once
#include "Drawing.h"
#include "PlaceCatalog.h"
#include "TripPainter.h"
#include <memory>

struct GeoPoint { double lat = 0, lon = 0; };

class MapPainter
{
public:
    struct Marker               // grad iz plana
    {
        td::INT4 cityID;
        td::String name;
        GeoPoint pos;
    };
private:
    struct Polygon
    {
        std::vector<gui::Point> world;      // projektovane koordinate, ne zavise od zumiranja
        bool isDisputed = false;            // sporna granica: samo isprekidana linija, bez povrsine
        std::unique_ptr<gui::Shape> shape;  // u koordinatama ekrana
        double left, top, right, bottom;
    };
    struct Route
    {
        GeoPoint from, to;
        td::String fromName, toName;
        TransportKind kind = TransportKind::Plane;
        Mark mark = Mark::Outbound;
        bool isReturn = false;
    };

    struct AnimationStep
    {
        td::String text;
        Mark mark = Mark::Outbound;
        int route;              // indeks u _routes, -1 = zadrzavanje u gradu
        double seconds;
    };
    struct Curve { gui::Point from, ctrl, to; };    // Bezierova kriva u koordinatama ekrana

    const PlaceCatalog& _catalog;
    std::vector<Polygon> _polygons;
    std::vector<gui::Point> _buffer;
    std::vector<Marker> _markers;
    std::vector<Route> _routes;
    td::String _missing;        // mjesta bez poznatih koordinata
    gui::Size _size = { 0, 0 };
    double _fitScale = 1;       // skala pri kojoj cijela Evropa stane u prozor
    double _zoom = 1;
    gui::Point _center;         // projektovana tacka u sredini prozora
    bool _shapesValid = false;
    std::vector<AnimationStep> _steps;
    double _time = -1;          // sekunde od pocetka animacije, < 0 = nema animacije
    td::INT4 _selectedCity = 0;

    static gui::Point project(const GeoPoint& p);   // Mercatorova projekcija
    gui::Point toScreen(const gui::Point& world) const;
    static gui::Point controlPoint(const gui::Point& from, const gui::Point& to, TransportKind kind);
    static gui::Point curvePoint(const Curve& c, double t);
    // Koliko koraka u zadanom smjeru treba od tacke do ruba karte
    double stepsToEdge(const gui::Point& start, const gui::Point& dir) const;
    // Mjesto na ekranu; za cilj van Evrope to je tacka iza ruba karte
    gui::Point placeOnScreen(const GeoPoint& pos, const GeoPoint& other) const;
    Curve screenCurve(const Route& route) const;
    static double visiblePart(const Route& route, double t);
    bool locate(const td::String& name, const City& city, bool isCitySide, GeoPoint& pos) const;
    void addMissing(const td::String& name);
    int addRoute(const Transport& t, const City& city);     // indeks rute, -1 ako mjesto nije poznato
    void addSteps(const Trip& trip, int outbound, int inbound);
    void updateShapes();
    double minZoom() const;         // pri njemu karta tacno pokriva prozor
    void limitView();               // ne dozvoljava da se vidi preko ruba karte
    void drawDisputed(const Polygon& border, const Palette& palette) const;
    void drawRoute(const Route& route, double t, const Palette& palette);           // dio linije od pocetka do t
    void drawVehicle(const Route& route, double t, const Palette& palette);
    void drawLabel(const td::String& text, const gui::Point& pt, const Palette& palette, bool bold);
    void drawStop(const GeoPoint& pos, const GeoPoint& other, const td::String& name, td::ColorID color, std::vector<gui::Point>& labels,
                  const Palette& palette);
    void drawStops(const Palette& palette);
    void drawAnimation(const Palette& palette);
    void drawCaption(const AnimationStep& step, const Palette& palette);
    void drawLegend(const Palette& palette);
public:
    MapPainter(const PlaceCatalog& catalog);
    bool load(const td::String& fileName);

    // Vraca false za velicinu u kojoj se karta ne moze crtati (natID takve javi prije nego sto prikaze prozor)
    bool setSize(const gui::Size& size);
    void setCities(const std::vector<City>& cities);
    void setTrip(const Trip* pTrip);
    bool hasTrip() const { return !_routes.empty(); }
    const td::String& missingPlaces() const { return _missing; }

    void showAll();                 // cijela Evropa
    void showTrip();                // priblizi izabrano putovanje
    void zoom(double factor, const gui::Point& around);
    void pan(double dx, double dy);
    double getZoom() const { return _zoom; }

    // Trenutak animacije; vraca false kad je animacija gotova
    bool setTime(double seconds);
    // Grad ispod kursora, ili nullptr
    const Marker* markerAt(const gui::Point& pt) const;

    void draw(bool darkMode);
};
