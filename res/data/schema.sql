-- Sema plana putovanja (SQLite). Iznosi su u centima, datumi kao tekst GGGG-MM-DD.
-- Iz ove datoteke tools/make_plans.py pravi empty.db i example.db.

CREATE TABLE plan_info (
    version INTEGER NOT NULL);

CREATE TABLE city (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    country TEXT NOT NULL,
    night_price INTEGER NOT NULL,
    lat REAL NOT NULL,
    lon REAL NOT NULL,
    has_position INTEGER NOT NULL,
    note TEXT NOT NULL);

CREATE TABLE transport (
    id INTEGER PRIMARY KEY,
    city_id INTEGER NOT NULL,
    direction INTEGER NOT NULL,         -- 0 polazak, 1 povratak
    kind INTEGER NOT NULL,              -- 0 avion, 1 autobus, 2 voz, 3 brod, 4 drugo
    origin TEXT NOT NULL,
    destination TEXT NOT NULL,
    travel_date TEXT NOT NULL,
    price INTEGER NOT NULL,
    extra INTEGER NOT NULL,
    note TEXT NOT NULL,
    FOREIGN KEY (city_id) REFERENCES city (id));

CREATE TABLE stay (
    id INTEGER PRIMARY KEY,
    city_id INTEGER NOT NULL,
    name TEXT NOT NULL,
    night_price INTEGER NOT NULL,
    note TEXT NOT NULL,
    FOREIGN KEY (city_id) REFERENCES city (id));

CREATE TABLE transfer (
    id INTEGER PRIMARY KEY,
    city_id INTEGER NOT NULL,
    stay_id INTEGER NOT NULL,           -- 0 = vrijedi za svaki smjestaj
    use_for INTEGER NOT NULL,           -- 0 oba smjera, 1 dolazak, 2 odlazak
    kind INTEGER NOT NULL,              -- 0 autobus, 1 metro, 2 tramvaj, 3 voz, 4 taksi, 5 pjeske, 6 drugo
    station TEXT NOT NULL,
    line TEXT NOT NULL,
    price INTEGER NOT NULL,
    travel_minutes INTEGER NOT NULL,
    wait_minutes INTEGER NOT NULL,
    vehicles INTEGER NOT NULL,
    note TEXT NOT NULL,
    FOREIGN KEY (city_id) REFERENCES city (id));

CREATE TABLE favorite (
    outbound_id INTEGER NOT NULL,
    return_id INTEGER NOT NULL,
    stay_id INTEGER NOT NULL,
    PRIMARY KEY (outbound_id, return_id, stay_id));

CREATE INDEX transport_city ON transport (city_id, direction, travel_date);
CREATE INDEX stay_city ON stay (city_id);
CREATE INDEX transfer_city ON transfer (city_id);
