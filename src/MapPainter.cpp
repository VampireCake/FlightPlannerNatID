#include "MapPainter.h"
#include <fo/FileOperations.h>
#include <gui/Transformation.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace
{
    constexpr double cPi = 3.14159265358979323846;
    constexpr double cMaxZoom = 24;
    constexpr double cMinSize = 100;
    constexpr double cMarkerRadius = 5;
    constexpr double cRouteSeconds = 2.8;   // trajanje jedne voznje u animaciji
    constexpr double cStopSeconds = 1.6;    // trajanje koraka u gradu
    constexpr double cSymbolScale = 1.25;   // velicina slicica na karti
    constexpr double cLineGap = 4;          // razmak pravih linija polaska i povratka
    // Dio karte koji se vidi na pocetku
    constexpr GeoPoint cNorthWest{ 62.5, -13.0 };
    constexpr GeoPoint cSouthEast{ 34.5, 37.0 };
    // Granice karte: preko njih nema podataka, pa pogled ne smije izaci van
    constexpr GeoPoint cMapNorthWest{ 73.0, -30.0 };
    constexpr GeoPoint cMapSouthEast{ 25.0, 65.0 };

    bool isOnMap(const GeoPoint& p) { return regionOf(p.lat, p.lon) == Region::Europe; }

    // Smjer u kojem linija izlazi sa karte (y osa ide nadole)
    gui::Point directionOf(Region region)
    {
        switch (region)
        {
            case Region::NorthAmerica: return gui::Point(-1, 0);
            case Region::SouthAmerica: return gui::Point(-1, 1);
            case Region::Africa: return gui::Point(0, 1);
            case Region::Australia: return gui::Point(1, 1);
            case Region::Asia: return gui::Point(1, 0);
            default: return gui::Point(0, 0);
        }
    }

    // Slicica prevoznog sredstva okrenutog udesno, nacrtana oko tacke (0, 0)
    struct Symbol
    {
        std::vector<gui::Point> body;
        std::vector<gui::Rect> windows;
        std::vector<gui::Point> wheels;
    };

    const Symbol& symbolFor(TransportKind kind)
    {
        static const Symbol plane{ { { 13, 0 }, { 9, -2 }, { 3, -2 }, { -3, -11 }, { -6, -11 }, { -3, -2 }, { -8, -2 },
            { -11, -5 }, { -13, -5 }, { -11, 0 }, { -13, 5 }, { -11, 5 }, { -8, 2 }, { -3, 2 }, { -6, 11 }, { -3, 11 },
            { 3, 2 }, { 9, 2 } }, {}, {} };
        static const Symbol bus{ { { -14, -8 }, { 12, -8 }, { 14, -3 }, { 14, 6 }, { -14, 6 } },
            { { -12, -5, -7, 0 }, { -5, -5, 0, 0 }, { 2, -5, 7, 0 }, { 9, -5, 12, 0 } }, { { -8, 6 }, { 8, 6 } } };
        static const Symbol train{ { { -17, -7 }, { 6, -7 }, { 13, -3 }, { 17, 3 }, { 17, 6 }, { -17, 6 } },
            { { -15, -4, -11, 0 }, { -9, -4, -5, 0 }, { -3, -4, 1, 0 }, { 5, -4, 10, 0 } },
            { { -12, 6 }, { -5, 6 }, { 5, 6 }, { 12, 6 } } };
        static const Symbol ship{ { { -15, 1 }, { -9, 1 }, { -9, -5 }, { -5, -5 }, { -5, -11 }, { -1, -11 }, { -1, -5 },
            { 6, -5 }, { 8, 1 }, { 17, 1 }, { 11, 9 }, { -12, 9 } },
            { { -7, -3, -4, 0 }, { -2, -3, 1, 0 }, { 3, -3, 5, 0 } }, {} };
        static const Symbol arrow{ { { 11, 0 }, { -8, -8 }, { -4, 0 }, { -8, 8 } }, {}, {} };
        switch (kind)
        {
            case TransportKind::Plane: return plane;
            case TransportKind::Bus: return bus;
            case TransportKind::Train: return train;
            case TransportKind::Ship: return ship;
            default: return arrow;
        }
    }
}

MapPainter::MapPainter(const PlaceCatalog& catalog)
: _catalog(catalog)
{
    showAll();
}

gui::Point MapPainter::project(const GeoPoint& p)
{
    const double lat = p.lat * cPi / 180;
    return gui::Point(p.lon * cPi / 180, -std::log(std::tan(cPi / 4 + lat / 2)));
}

gui::Point MapPainter::toScreen(const gui::Point& world) const
{
    const double scale = _fitScale * _zoom;
    return gui::Point((world.x - _center.x) * scale + _size.width / 2, (world.y - _center.y) * scale + _size.height / 2);
}

bool MapPainter::load(const td::String& fileName)
{
    std::ifstream file;
    if (!fo::openExistingBinaryFile(file, fileName))
        return false;
    _polygons.clear();
    std::string line;
    while (std::getline(file, line))
    {
        if (line.empty() || (line[0] != 'P' && line[0] != 'D'))
            continue;
        std::istringstream row(line.substr(1));
        row.imbue(std::locale::classic());
        size_t nPoints = 0;
        row >> nPoints;
        Polygon polygon;
        polygon.isDisputed = line[0] == 'D';
        GeoPoint p;
        while (polygon.world.size() < nPoints && row >> p.lon >> p.lat)
            polygon.world.push_back(project(p));
        if (polygon.world.size() != nPoints || nPoints < 2)
            continue;
        polygon.left = polygon.right = polygon.world[0].x;
        polygon.top = polygon.bottom = polygon.world[0].y;
        for (const auto& pt : polygon.world)
        {
            polygon.left = std::min(polygon.left, pt.x);
            polygon.right = std::max(polygon.right, pt.x);
            polygon.top = std::min(polygon.top, pt.y);
            polygon.bottom = std::max(polygon.bottom, pt.y);
        }
        _polygons.push_back(std::move(polygon));
    }
    _shapesValid = false;
    return !_polygons.empty();
}

bool MapPainter::setSize(const gui::Size& size)
{
    if (size.width < cMinSize || size.height < cMinSize)
        return false;
    _size = size;
    const gui::Point nw = project(cNorthWest), se = project(cSouthEast);
    _fitScale = std::min(size.width / (se.x - nw.x), size.height / (se.y - nw.y));
    limitView();
    return true;
}

void MapPainter::setCities(const std::vector<City>& cities)
{
    _markers.clear();
    for (const auto& city : cities)
        if (city.hasPosition && isOnMap(GeoPoint{ city.lat, city.lon }))
            _markers.push_back(Marker{ city.id, city.name, GeoPoint{ city.lat, city.lon } });
}

bool MapPainter::locate(const td::String& name, const City& city, bool isCitySide, GeoPoint& pos) const
{
    if (const Place* place = _catalog.find(name))
    {
        pos = GeoPoint{ place->lat, place->lon };
        return true;
    }
    if (isCitySide && city.hasPosition)     // nepoznata stanica u gradu: koristi se sam grad
    {
        pos = GeoPoint{ city.lat, city.lon };
        return true;
    }
    return false;
}

void MapPainter::addMissing(const td::String& name)
{
    if (!_missing.isEmpty())
        _missing += ", ";
    _missing += name;
}

int MapPainter::addRoute(const Transport& t, const City& city)
{
    Route route;
    route.isReturn = t.direction == Direction::Return;
    route.kind = t.kind;
    route.mark = route.isReturn ? Mark::Return : Mark::Outbound;
    route.fromName = t.origin;
    route.toName = t.destination;
    // Grad je polaziste povratka, a odrediste polaska
    const bool hasFrom = locate(t.origin, city, route.isReturn, route.from);
    const bool hasTo = locate(t.destination, city, !route.isReturn, route.to);
    if (!hasFrom)
        addMissing(t.origin);
    if (!hasTo)
        addMissing(t.destination);
    if (!hasFrom || !hasTo || (!isOnMap(route.from) && !isOnMap(route.to)))
        return -1;              // bar jedan kraj mora biti na karti
    _routes.push_back(route);
    return static_cast<int>(_routes.size()) - 1;
}

void MapPainter::addSteps(const Trip& trip, int outbound, int inbound)
{
    // Kartica putovanja vec ima korake po redu; prvi je polazak, a posljednji povratak
    TripPainter card;
    card.setTrip(&trip);
    const auto& steps = card.steps();
    for (size_t i = 0; i < steps.size(); ++i)
    {
        AnimationStep step;
        step.text = steps[i].date.isEmpty() ? steps[i].title : draw::join(steps[i].date, "  ", steps[i].title);
        step.text = draw::join(step.text, ", ", steps[i].details);
        step.mark = steps[i].mark;
        step.route = i == 0 ? outbound : i + 1 == steps.size() ? inbound : -1;
        step.seconds = step.route >= 0 ? cRouteSeconds : cStopSeconds;
        _steps.push_back(step);
    }
}

void MapPainter::setTrip(const Trip* pTrip)
{
    _routes.clear();
    _steps.clear();
    _missing.clean();
    _selectedCity = 0;
    _time = -1;
    if (!pTrip)
        return;
    _selectedCity = pTrip->city.id;
    const int outbound = addRoute(pTrip->outbound, pTrip->city);
    const int inbound = addRoute(pTrip->inbound, pTrip->city);
    addSteps(*pTrip, outbound, inbound);
}

bool MapPainter::setTime(double seconds)
{
    double total = 0;
    for (const auto& step : _steps)
        total += step.seconds;
    _time = seconds < total ? seconds : -1;
    return _time >= 0;
}

void MapPainter::showAll()
{
    const gui::Point nw = project(cNorthWest), se = project(cSouthEast);
    _center = gui::Point((nw.x + se.x) / 2, (nw.y + se.y) / 2);
    _zoom = 1;
    limitView();
}

void MapPainter::showTrip()
{
    if (_routes.empty() || _size.width < 1)
        return showAll();
    double left = 1e9, right = -1e9, top = 1e9, bottom = -1e9;
    for (const auto& route : _routes)
    {
        if (!isOnMap(route.from) || !isOnMap(route.to))
            return showAll();           // da se vidi kako linija izlazi sa karte
        const gui::Point from = project(route.from), to = project(route.to);
        for (const gui::Point& p : { from, to, curvePoint(Curve{ from, controlPoint(from, to, route.kind), to }, 0.5) })
        {
            left = std::min(left, p.x); right = std::max(right, p.x);
            top = std::min(top, p.y); bottom = std::max(bottom, p.y);
        }
    }
    _center = gui::Point((left + right) / 2, (top + bottom) / 2);
    const double margin = 1.7;      // prostor za natpise oko rute
    const double scale = std::min(_size.width / std::max((right - left) * margin, 1e-3),
                                  _size.height / std::max((bottom - top) * margin, 1e-3));
    _zoom = std::clamp(scale / _fitScale, 1.0, cMaxZoom / 3);
    limitView();
}

double MapPainter::minZoom() const
{
    const gui::Point nw = project(cMapNorthWest), se = project(cMapSouthEast);
    return std::max(_size.width / (se.x - nw.x), _size.height / (se.y - nw.y)) / _fitScale;
}

void MapPainter::limitView()
{
    _shapesValid = false;
    if (_size.width < 1)
        return;                     // velicina prozora jos nije poznata
    _zoom = std::max(_zoom, minZoom());
    // Rub prozora moze doci najdalje do ruba karte
    const gui::Point nw = project(cMapNorthWest), se = project(cMapSouthEast);
    const double halfWidth = _size.width / 2 / (_fitScale * _zoom), halfHeight = _size.height / 2 / (_fitScale * _zoom);
    _center.x = std::max(nw.x + halfWidth, std::min(_center.x, se.x - halfWidth));
    _center.y = std::max(nw.y + halfHeight, std::min(_center.y, se.y - halfHeight));
}

void MapPainter::zoom(double factor, const gui::Point& around)
{
    const double newZoom = std::clamp(_zoom * factor, minZoom(), cMaxZoom);
    // Tacka ispod kursora ostaje na istom mjestu
    const double dx = around.x - _size.width / 2, dy = around.y - _size.height / 2;
    const double change = (1 / _zoom - 1 / newZoom) / _fitScale;
    _center.x += dx * change;
    _center.y += dy * change;
    _zoom = newZoom;
    limitView();
}

void MapPainter::pan(double dx, double dy)
{
    const double scale = _fitScale * _zoom;
    _center.x -= dx / scale;
    _center.y -= dy / scale;
    limitView();
}

void MapPainter::updateShapes()
{
    if (_shapesValid)
        return;
    for (auto& polygon : _polygons)
    {
        if (polygon.isDisputed)
            continue;                   // drawDisputed crta direktno iz projektovanih tacaka
        _buffer.clear();
        for (const auto& pt : polygon.world)
            _buffer.push_back(toScreen(pt));
        if (polygon.shape)
            polygon.shape->updateNodes(_buffer.data(), _buffer.size());
        else
        {
            polygon.shape = std::make_unique<gui::Shape>();
            polygon.shape->createPolygon(_buffer.data(), _buffer.size(), 1);
        }
    }
    _shapesValid = true;
}

gui::Point MapPainter::controlPoint(const gui::Point& from, const gui::Point& to, TransportKind kind)
{
    // Uvijek lijevo od smjera kretanja: zato se linije polaska i povratka razdvajaju
    const double bend = kind == TransportKind::Plane ? 0.28 : 0;        // 0 = prava linija
    const double dx = to.x - from.x, dy = to.y - from.y;
    return gui::Point((from.x + to.x) / 2 + dy * bend, (from.y + to.y) / 2 - dx * bend);
}

gui::Point MapPainter::curvePoint(const Curve& curve, double t)
{
    const double a = (1 - t) * (1 - t), b = 2 * t * (1 - t), c = t * t;
    return gui::Point(a * curve.from.x + b * curve.ctrl.x + c * curve.to.x, a * curve.from.y + b * curve.ctrl.y + c * curve.to.y);
}

double MapPainter::stepsToEdge(const gui::Point& start, const gui::Point& dir) const
{
    double steps = std::max(_size.width, _size.height);
    if (dir.x != 0)
        steps = std::min(steps, dir.x > 0 ? _size.width - start.x : start.x);
    if (dir.y != 0)
        steps = std::min(steps, _size.height - start.y);
    return std::max(steps, 0.0);
}

gui::Point MapPainter::placeOnScreen(const GeoPoint& pos, const GeoPoint& other) const
{
    if (isOnMap(pos))
        return toScreen(project(pos));
    // Cilj je bar jos toliko iza ruba, pa linije odlaze sa karte razdvojene i djeluje da je daleko
    const gui::Point start = toScreen(project(other));
    const gui::Point dir = directionOf(regionOf(pos.lat, pos.lon));
    const double edge = stepsToEdge(start, dir);
    const double steps = edge + std::max(edge, 0.5 * _size.height);
    return gui::Point(start.x + dir.x * steps, start.y + dir.y * steps);
}

MapPainter::Curve MapPainter::screenCurve(const Route& route) const
{
    gui::Point from = placeOnScreen(route.from, route.to), to = placeOnScreen(route.to, route.from);
    const double dx = to.x - from.x, dy = to.y - from.y, length = std::hypot(dx, dy);
    if (route.kind != TransportKind::Plane && length > 1)
    {
        // Prave linije polaska i povratka bi se poklopile, pa se svaka pomjeri malo ulijevo
        const double moveX = dy / length * cLineGap, moveY = -dx / length * cLineGap;
        from = gui::Point(from.x + moveX, from.y + moveY);
        to = gui::Point(to.x + moveX, to.y + moveY);
    }
    return Curve{ from, controlPoint(from, to, route.kind), to };
}

// Dio puta van karte se ne animira, jer se vozilo tamo ionako ne vidi
double MapPainter::visiblePart(const Route& route, double t)
{
    constexpr double cVisible = 0.6;
    if (!isOnMap(route.to))
        return t * cVisible;
    if (!isOnMap(route.from))
        return 1 - cVisible + t * cVisible;
    return t;
}

void MapPainter::drawDisputed(const Polygon& border, const Palette& palette) const
{
    // Obje strane su vec nacrtale punu liniju, pa se prvo prekrije bojom kopna
    const struct { td::ColorID color; float width; td::LinePattern pattern; } passes[] = {
        { palette.land, 3, td::LinePattern::Solid }, { palette.border, 1.5f, td::LinePattern::Dash } };
    for (const auto& pass : passes)
    {
        gui::Shape line;
        gui::Shape::Bezier path = line.createBezier(pass.width, pass.pattern);
        path.moveTo(toScreen(border.world[0]));
        for (size_t i = 1; i < border.world.size(); ++i)
            path.lineTo(toScreen(border.world[i]));
        line.drawWire(pass.color);
    }
}

void MapPainter::drawRoute(const Route& route, double t, const Palette& palette)
{
    // Prvi dio kvadratne Bezierove krive je opet kvadratna kriva, samo s blizom kontrolnom tackom
    const Curve c = screenCurve(route);
    const gui::Point ctrl(c.from.x + (c.ctrl.x - c.from.x) * t, c.from.y + (c.ctrl.y - c.from.y) * t);
    const td::LinePattern pattern = route.isReturn ? td::LinePattern::Dash : td::LinePattern::Solid;
    gui::Shape line;
    line.createBezier(3, pattern).moveTo(c.from).quadraticTo(curvePoint(c, t), ctrl);
    line.drawWire(palette.color(route.mark));
}

void MapPainter::drawVehicle(const Route& route, double t, const Palette& palette)
{
    const Curve curve = screenCurve(route);
    const gui::Point pos = curvePoint(curve, t);
    const double dx = (1 - t) * (curve.ctrl.x - curve.from.x) + t * (curve.to.x - curve.ctrl.x);
    const double dy = (1 - t) * (curve.ctrl.y - curve.from.y) + t * (curve.to.y - curve.ctrl.y);
    // Avion se okrece duz linije, a autobus, voz i brod ostaju uspravni i samo gledaju lijevo ili desno
    const bool turns = route.kind == TransportKind::Plane || route.kind == TransportKind::Other;
    const double angle = turns ? std::atan2(dy, dx) : 0;
    const double flip = !turns && dx < 0 ? -1 : 1;
    const double c = std::cos(angle), s = std::sin(angle);

    // Prebacuje tacku slicice na njeno mjesto na karti
    const auto place = [&](double x, double y)
    {
        x *= flip * cSymbolScale;
        y *= cSymbolScale;
        return gui::Point(pos.x + x * c - y * s, pos.y + x * s + y * c);
    };
    const auto drawPolygon = [&](const std::vector<gui::Point>& points, td::ColorID fill)
    {
        std::vector<gui::Point> placed;
        for (const gui::Point& p : points)
            placed.push_back(place(p.x, p.y));
        gui::Shape shape;
        shape.createPolygon(placed.data(), placed.size(), 1);
        shape.drawFillAndWire(fill, palette.back);
    };

    const Symbol& symbol = symbolFor(route.kind);
    drawPolygon(symbol.body, palette.color(route.mark));
    for (const gui::Rect& w : symbol.windows)
        drawPolygon({ { w.left, w.top }, { w.right, w.top }, { w.right, w.bottom }, { w.left, w.bottom } }, palette.back);
    for (const gui::Point& w : symbol.wheels)
    {
        const gui::Point center = place(w.x, w.y);
        draw::dot(center.x, center.y, 3, palette.text, palette.back, 1);
    }
}

void MapPainter::drawLabel(const td::String& text, const gui::Point& pt, const Palette& palette, bool bold)
{
    const gui::Font::ID font = bold ? gui::Font::ID::SystemBold : gui::Font::ID::SystemSmaller;
    gui::Size size;
    gui::DrawableString::measure(text, size, font);
    double left = pt.x + 9;
    if (left + size.width + 6 > _size.width)
        left = pt.x - 15 - size.width;
    const double top = pt.y - size.height / 2;
    if (bold)
        draw::roundedBox(left - 4, top - 2, left + size.width + 6, top + size.height + 2, 4, palette.back);
    gui::DrawableString::draw(text, gui::Point(left, top), font, palette.text);
}

void MapPainter::drawStop(const GeoPoint& pos, const GeoPoint& other, const td::String& name, td::ColorID color, std::vector<gui::Point>& labels,
                          const Palette& palette)
{
    gui::Point pt = placeOnScreen(pos, other);
    if (isOnMap(pos))
        draw::dot(pt.x, pt.y, cMarkerRadius + 1, palette.back, color, 3);
    else
    {
        // Naziv dalekog grada stoji uz rub karte, izmedju dvije linije
        gui::Size size;
        gui::DrawableString::measure(name, size, gui::Font::ID::SystemBold);
        const gui::Point start = toScreen(project(other)), dir = directionOf(regionOf(pos.lat, pos.lon));
        const double steps = stepsToEdge(start, dir) - 24;
        pt.x = std::clamp(start.x + dir.x * steps - size.width / 2 - 9, 4.0, std::max(4.0, _size.width - size.width - 20));
        pt.y = std::clamp(start.y + dir.y * steps, 70.0, std::max(70.0, _size.height - 20));
    }
    for (const gui::Point& label : labels)
        if (std::fabs(label.x - pt.x) < 60 && std::fabs(label.y - pt.y) < 16)
            return;                         // natpisi bi se preklopili
    drawLabel(name, pt, palette, true);
    labels.push_back(pt);
}

void MapPainter::drawStops(const Palette& palette)
{
    std::vector<gui::Point> labels;         // isti aerodrom se natpisuje jednom
    for (const auto& route : _routes)
    {
        drawStop(route.from, route.to, route.fromName, palette.color(route.mark), labels, palette);
        drawStop(route.to, route.from, route.toName, palette.color(route.mark), labels, palette);
    }
}

void MapPainter::drawAnimation(const Palette& palette)
{
    // Trazi se korak u toku; predjene rute se crtaju cijele, a one koje tek dolaze nikako
    size_t current = 0;
    double start = 0;
    while (current + 1 < _steps.size() && _time >= start + _steps[current].seconds)
    {
        if (_steps[current].route >= 0)
            drawRoute(_routes[_steps[current].route], 1, palette);
        start += _steps[current].seconds;
        ++current;
    }
    const AnimationStep& step = _steps[current];
    double t = std::clamp((_time - start) / step.seconds, 0.0, 1.0);
    if (step.route >= 0)
        t = visiblePart(_routes[step.route], t);
    if (step.route >= 0)
        drawRoute(_routes[step.route], t, palette);
    else
    {
        // Zadrzavanje u gradu: krug koji raste oko grada
        const Route& last = _routes.back();
        const gui::Point city = last.isReturn ? placeOnScreen(last.from, last.to) : placeOnScreen(last.to, last.from);
        draw::dot(city.x, city.y, 10 + 8 * t, palette.color(step.mark), palette.back);
    }
    drawStops(palette);
    if (step.route >= 0)
        drawVehicle(_routes[step.route], t, palette);
    drawCaption(step, palette);
}

void MapPainter::drawCaption(const AnimationStep& step, const Palette& palette)
{
    gui::Size size;
    gui::DrawableString::measure(step.text, size, gui::Font::ID::SystemBold);
    const double width = std::min(size.width + 44, _size.width - 24);
    const double left = (_size.width - width) / 2;
    draw::roundedBox(left, 12, left + width, 44, 8, palette.back);
    draw::dot(left + 16, 28, 5, palette.color(step.mark), palette.back);
    draw::text(step.text, left + 30, 12, left + width - 8, 44, gui::Font::ID::SystemBold, palette.text);
}

void MapPainter::drawLegend(const Palette& palette)
{
    const double top = 12;
    draw::roundedBox(12, top, 172, top + 46, 6, palette.back);
    gui::Shape::drawLine(gui::Point(22, top + 14), gui::Point(54, top + 14), palette.color(Mark::Outbound), 3);
    gui::Shape::drawLine(gui::Point(22, top + 33), gui::Point(54, top + 33), palette.color(Mark::Return), 3, td::LinePattern::Dash);
    draw::text(gui::tr("outbound"), 62, top + 4, 168, top + 24, gui::Font::ID::SystemSmaller, palette.text);
    draw::text(gui::tr("return"), 62, top + 23, 168, top + 43, gui::Font::ID::SystemSmaller, palette.text);
}

const MapPainter::Marker* MapPainter::markerAt(const gui::Point& pt) const
{
    const Marker* best = nullptr;
    double bestDist = 14 * 14;
    for (const auto& marker : _markers)
    {
        const gui::Point p = toScreen(project(marker.pos));
        const double dist = (p.x - pt.x) * (p.x - pt.x) + (p.y - pt.y) * (p.y - pt.y);
        if (dist < bestDist)
        {
            bestDist = dist;
            best = &marker;
        }
    }
    return best;
}

void MapPainter::draw(bool darkMode)
{
    if (_size.width < 1 || _size.height < 1)
        return;
    const Palette& palette = Palette::get(darkMode);
    gui::Shape::drawRect(gui::Rect(0, 0, _size.width, _size.height), palette.sea);

    updateShapes();
    const gui::Rect view(0, 0, _size.width, _size.height);
    for (const auto& polygon : _polygons)
    {
        const gui::Point topLeft = toScreen(gui::Point(polygon.left, polygon.top));
        const gui::Point bottomRight = toScreen(gui::Point(polygon.right, polygon.bottom));
        if (bottomRight.x < 0 || bottomRight.y < 0 || topLeft.x > _size.width || topLeft.y > _size.height)
            continue;       // van prozora
        if (polygon.isDisputed)
            drawDisputed(polygon, palette);
        else
            polygon.shape->drawFillAndWire(palette.land, palette.border);
    }

    for (const auto& marker : _markers)
    {
        if (marker.cityID == _selectedCity && !_routes.empty())
            continue;       // izabrani grad ima svoj natpis
        const gui::Point pt = toScreen(project(marker.pos));
        draw::dot(pt.x, pt.y, cMarkerRadius, palette.color(Mark::Stay), palette.back);
        drawLabel(marker.name, pt, palette, false);
    }

    if (_time >= 0 && !_routes.empty())
        drawAnimation(palette);
    else
    {
        for (const auto& route : _routes)
            drawRoute(route, 1, palette);
        drawStops(palette);
        // Na pravim linijama su slicice na trecini puta, da se polazak i povratak ne preklope
        for (const auto& route : _routes)
        {
            double t = route.kind == TransportKind::Plane ? 0.5 : 0.33;
            if (!isOnMap(route.to))
                t = 0.2;                    // blize kucnom gradu, da ostane na karti
            else if (!isOnMap(route.from))
                t = 0.8;
            drawVehicle(route, t, palette);
        }
        if (!_routes.empty())
            drawLegend(palette);
    }
}
