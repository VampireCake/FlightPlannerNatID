#!/usr/bin/env python3
"""Pravi res/data/europe.txt i res/data/places.csv.

Pokretanje (potrebni node, npm i python paket shapely):
    npm i world-atlas all-the-cities airport-data
    python3 tools/make_map_data.py <folder sa node_modules>

Izvori:
    obrisi drzava  - Natural Earth 1:50m (public domain), npm paket world-atlas
    gradovi        - GeoNames (CC BY 4.0), npm paket all-the-cities
    aerodromi      - OpenFlights.org (ODbL), npm paket airport-data
"""
import json, subprocess, sys, os
from shapely.geometry import Point, Polygon, box
from shapely.validation import make_valid

NM = os.path.join(sys.argv[1], "node_modules")
OUT = os.path.join(os.path.dirname(__file__), "..", "res", "data")
WINDOW = box(-32.0, 23.0, 67.0, 74.0)      # malo sire od granica karte u MapPainter.cpp (cMapNorthWest, cMapSouthEast)

# ---------------------------------------------------------------- obrisi drzava
topo = json.load(open(os.path.join(NM, "world-atlas", "countries-50m.json")))
sx, sy = topo["transform"]["scale"]; tx, ty = topo["transform"]["translate"]
arcs = []
for arc in topo["arcs"]:
    x = y = 0; pts = []
    for dx, dy in arc:
        x += dx; y += dy
        pts.append((x * sx + tx, y * sy + ty))
    arcs.append(pts)

def simplify(pts):
    """Uproscava se luk, a ne poligon: susjedne drzave tako zadrzavaju istu granicu."""
    from shapely.geometry import LineString
    if len(pts) < 4: return pts
    if pts[0] == pts[-1]:                   # zatvoreno ostrvo
        half = len(pts) // 2
        return simplify(pts[:half + 1])[:-1] + simplify(pts[half:])
    return list(LineString(pts).simplify(0.045, preserve_topology=False).coords)
arcs = [simplify(a) for a in arcs]

def ring(ids):
    pts = []
    for i in ids:
        a = arcs[i] if i >= 0 else arcs[~i][::-1]
        pts += a[1:] if pts else a
    return pts

lines, nPts, nPoly = [], 0, 0
for g in topo["objects"]["countries"]["geometries"]:
    polys = g["arcs"] if g["type"] == "MultiPolygon" else [g["arcs"]] if g["type"] == "Polygon" else []
    parts = []
    for p in polys:
        outer = ring(p[0])
        if len(outer) < 4: continue
        xs = [q[0] for q in outer]
        if max(xs) - min(xs) > 300:             # Rusija prelazi 180. meridijan: istok se nastavlja preko 180
            outer = [(x + 360 if x < 0 else x, y) for x, y in outer]
        shp = make_valid(Polygon(outer)).intersection(WINDOW)
        for part in getattr(shp, "geoms", [shp]):
            if part.geom_type == "Polygon" and part.area > 0.012: parts.append(part)
    if not parts: continue
    lines.append(f"C {g['properties']['name']}")
    for part in parts:
        c = list(part.exterior.coords)[:-1]
        if len(c) < 3: continue
        lines.append(f"P {len(c)} " + " ".join(f"{x:.2f} {y:.2f}" for x, y in c))
        nPts += len(c); nPoly += 1
# ---------------------------------------------------------------- sporne granice, na karti isprekidane
def arc_ids(polygon): return {i if i >= 0 else ~i for r in polygon for i in r}

def shared_arcs(first, second, inside=None):
    """Zajednicki lukovi dvije teritorije; inside bira samo onaj poligon prve u kojem je zadana tacka."""
    shapes = {g["properties"]["name"]: g["arcs"] if g["type"] == "MultiPolygon" else [g["arcs"]]
              for g in topo["objects"]["countries"]["geometries"]}
    chosen = [p for p in shapes[first] if inside is None or Polygon(ring(p[0])).buffer(0).contains(Point(inside))]
    return set().union(*map(arc_ids, chosen)) & set().union(*map(arc_ids, shapes[second]))

disputed = shared_arcs("Kosovo", "Serbia") | shared_arcs("Russia", "Ukraine", inside=(34.2, 45.2))     # Kosovo i Krim
for i in sorted(disputed):
    lines.append(f"D {len(arcs[i])} " + " ".join(f"{x:.2f} {y:.2f}" for x, y in arcs[i]))
print("sporne granice:", len(disputed))

os.makedirs(OUT, exist_ok=True)
with open(os.path.join(OUT, "europe.txt"), "w", encoding="utf-8", newline="\n") as f:
    f.write("# Obrisi drzava, Natural Earth 1:50m (public domain). C = drzava, P = poligon, D = sporna granica (broj tacaka i parovi lon lat)\n")
    f.write("\n".join(lines) + "\n")
print("drzava:", sum(l[0] == "C" for l in lines), "poligona:", nPoly, "tacaka:", nPts)

# ---------------------------------------------------------------- katalog mjesta
# ime | GeoNames ime | drzava | ostala imena | aerodromi
CITIES = """
Sarajevo|Sarajevo|BA||SJJ
Mostar|Mostar|BA||OMO
Banja Luka|Banja Luka|BA||BNX
Tuzla|Tuzla|BA||TZL
Zenica|Zenica|BA||
Bihać|Bihać|BA||
Zagreb|Zagreb|HR||ZAG
Split|Split|HR||SPU
Dubrovnik|Dubrovnik|HR||DBV
Zadar|Zadar|HR||ZAD
Rijeka|Rijeka|HR||RJK
Pula|Pula|HR||PUY
Osijek|Osijek|HR||OSI
Beograd|Belgrade|RS|Belgrade|BEG
Niš|Niš|RS||INI
Novi Sad|Novi Sad|RS||
Novi Pazar|Novi Pazar|RS||
Podgorica|Podgorica|ME||TGD
Tivat|Tivat|ME||TIV
Skoplje|Skopje|MK|Skopje|SKP
Ohrid|Ohrid|MK||OHD
Priština|Pristina|XK|Pristina,Prishtina|PRN
Tirana|Tirana|AL||TIA
Ljubljana|Ljubljana|SI||LJU
Maribor|Maribor|SI||
Beč|Vienna|AT|Vienna,Wien|VIE
Graz|Graz|AT||GRZ
Linz|Linz|AT||LNZ
Salzburg|Salzburg|AT||SZG
Innsbruck|Innsbruck|AT||INN
Budimpešta|Budapest|HU|Budapest|BUD
Prag|Prague|CZ|Prague,Praha|PRG
Brno|Brno|CZ||BRQ
Bratislava|Bratislava|SK||BTS
Varšava|Warsaw|PL|Warsaw,Warszawa|WAW,WMI
Krakow|Kraków|PL|Krakov|KRK
Gdanjsk|Gdańsk|PL|Gdańsk|GDN
Vroclav|Wrocław|PL|Wrocław|WRO
Poznanj|Poznań|PL|Poznań|POZ
Berlin|Berlin|DE||BER
Minhen|Munich|DE|Munich,München,Muenchen|MUC,FMM
Frankfurt|Frankfurt am Main|DE|Frankfurt am Main|FRA,HHN
Hamburg|Hamburg|DE||HAM
Keln|Köln|DE|Köln,Cologne,Koeln|CGN
Diseldorf|Düsseldorf|DE|Düsseldorf,Duesseldorf|DUS,NRN
Dortmund|Dortmund|DE||DTM
Štutgart|Stuttgart|DE|Stuttgart|STR
Nirnberg|Nürnberg|DE|Nürnberg,Nuremberg|NUE
Lajpcig|Leipzig|DE|Leipzig|LEJ
Drezden|Dresden|DE|Dresden|DRS
Hanover|Hannover|DE|Hannover|HAJ
Bremen|Bremen|DE||BRE
Karlsruhe|Karlsruhe|DE||FKB
Cirih|Zürich|CH|Zürich,Zurich|ZRH
Ženeva|Genève|CH|Genève,Geneva|GVA
Bern|Bern|CH||
Bazel|Basel|CH|Basel|BSL
Milano|Milan|IT|Milan|MXP,LIN,BGY
Rim|Rome|IT|Rome,Roma|FCO,CIA
Venecija|Venice|IT|Venice,Venezia|VCE,TSF
Bolonja|Bologna|IT|Bologna|BLQ
Firenca|Florence|IT|Florence,Firenze|FLR
Piza|Pisa|IT|Pisa|PSA
Napulj|Naples|IT|Napoli,Naples|NAP
Torino|Turin|IT|Turin|TRN
Verona|Verona|IT||VRN
Bari|Bari|IT||BRI
Trst|Trieste|IT|Trieste|TRS
Palermo|Palermo|IT||PMO
Katanija|Catania|IT|Catania|CTA
Pariz|Paris|FR|Paris|CDG,ORY,BVA
Lion|Lyon|FR|Lyon|LYS
Nica|Nice|FR|Nice|NCE
Marsej|Marseille|FR|Marseille|MRS
Tuluz|Toulouse|FR|Toulouse|TLS
Bordo|Bordeaux|FR|Bordeaux|BOD
Strazbur|Strasbourg|FR|Strasbourg|SXB
Brisel|Brussels|BE|Brussels,Bruxelles|BRU,CRL
Antverpen|Antwerpen|BE|Antwerpen,Antwerp|ANR
Amsterdam|Amsterdam|NL||AMS
Roterdam|Rotterdam|NL|Rotterdam|RTM
Ajndhoven|Eindhoven|NL|Eindhoven|EIN
Luksemburg|Luxembourg|LU|Luxembourg|LUX
London|London|GB||LHR,LGW,STN,LTN
Mančester|Manchester|GB|Manchester|MAN
Edinburg|Edinburgh|GB|Edinburgh|EDI
Birmingem|Birmingham|GB|Birmingham|BHX
Liverpul|Liverpool|GB|Liverpool|LPL
Dablin|Dublin|IE|Dublin|DUB
Madrid|Madrid|ES||MAD
Barselona|Barcelona|ES|Barcelona|BCN,GRO
Valensija|Valencia|ES|Valencia|VLC
Sevilja|Sevilla|ES|Sevilla,Seville|SVQ
Malaga|Málaga|ES|Málaga|AGP
Bilbao|Bilbao|ES||BIO
Palma|Palma|ES|Palma de Mallorca|PMI
Lisabon|Lisbon|PT|Lisbon,Lisboa|LIS
Porto|Porto|PT||OPO
Kopenhagen|Copenhagen|DK|Copenhagen,København|CPH
Stokholm|Stockholm|SE|Stockholm|ARN,NYO
Geteborg|Göteborg|SE|Göteborg,Gothenburg|GOT
Malme|Malmö|SE|Malmö|MMX
Oslo|Oslo|NO||OSL,TRF
Bergen|Bergen|NO||BGO
Helsinki|Helsinki|FI||HEL
Talin|Tallinn|EE|Tallinn|TLL
Riga|Riga|LV||RIX
Vilnius|Vilnius|LT||VNO
Kaunas|Kaunas|LT||KUN
Reykjavik|Reykjavík|IS|Reykjavík|KEF
Atina|Athens|GR|Athens|ATH
Solun|Thessaloníki|GR|Thessaloniki|SKG
Sofija|Sofia|BG|Sofia|SOF
Varna|Varna|BG||VAR
Bukurešt|Bucharest|RO|Bucharest,București|OTP
Kluž|Cluj-Napoca|RO|Cluj-Napoca,Cluj|CLJ
Temišvar|Timişoara|RO|Timisoara,Timișoara|TSR
Kišinjev|Chisinau|MD|Chisinau|
Kijev|Kyiv|UA|Kyiv,Kiev|KBP
Lavov|Lviv|UA|Lviv|LWO
Istanbul|Istanbul|TR||IST,SAW
Antalija|Antalya|TR|Antalya|AYT
Izmir|İzmir|TR|İzmir|ADB
Ankara|Ankara|TR||ESB
Malta|Valletta|MT|Valletta|MLA
Larnaka|Larnaca|CY|Larnaca,Lárnaka|LCA
Njujork|New York City|US|New York,New York City,NYC|JFK,EWR,LGA
Vašington|Washington, D.C.|US|Washington|IAD,DCA
Boston|Boston|US||BOS
Čikago|Chicago|US|Chicago|ORD,MDW
Majami|Miami|US|Miami|MIA
Los Anđeles|Los Angeles|US|Los Angeles|LAX
San Francisko|San Francisco|US|San Francisco|SFO
Las Vegas|Las Vegas|US||LAS
Sijetl|Seattle|US|Seattle|SEA
Dalas|Dallas|US|Dallas|DFW
Atlanta|Atlanta|US||ATL
Hjuston|Houston|US|Houston|IAH
Toronto|Toronto|CA||YYZ
Montreal|Montréal|CA|Montréal|YUL
Vankuver|Vancouver|CA|Vancouver|YVR
Meksiko Siti|Mexico City|MX|Mexico City|MEX
Kankun|Cancún|MX|Cancún|CUN
Havana|Havana|CU||HAV
Bogota|Bogotá|CO|Bogotá|BOG
Lima|Lima|PE||LIM
Kito|Quito|EC|Quito|UIO
Rio de Žaneiro|Rio de Janeiro|BR|Rio de Janeiro|GIG
Sao Paulo|São Paulo|BR|São Paulo|GRU
Buenos Ajres|Buenos Aires|AR|Buenos Aires|EZE
Santjago|Santiago|CL|Santiago|SCL
Montevideo|Montevideo|UY||MVD
Kairo|Cairo|EG|Cairo|CAI
Hurgada|Hurghada|EG|Hurghada|HRG
Marakeš|Marrakesh|MA|Marrakesh,Marrakech|RAK
Kazablanka|Casablanca|MA|Casablanca|CMN
Tunis|Tunis|TN||TUN
Alžir|Algiers|DZ|Algiers|ALG
Dakar|Dakar|SN||DSS
Lagos|Lagos|NG||LOS
Akra|Accra|GH|Accra|ACC
Adis Abeba|Addis Ababa|ET|Addis Ababa|ADD
Najrobi|Nairobi|KE|Nairobi|NBO
Zanzibar|Zanzibar|TZ||ZNZ
Johanesburg|Johannesburg|ZA|Johannesburg|JNB
Kejptaun|Cape Town|ZA|Cape Town|CPT
Dubai|Dubai|AE||DXB
Abu Dabi|Abu Dhabi|AE|Abu Dhabi|AUH
Doha|Doha|QA||DOH
Rijad|Riyadh|SA|Riyadh|RUH
Džeda|Jeddah|SA|Jeddah|JED
Medina|Medina|SA||MED
Aman|Amman|JO|Amman|AMM
Bejrut|Beirut|LB|Beirut|BEY
Tbilisi|Tbilisi|GE||TBS
Delhi|New Delhi|IN|New Delhi,Nju Delhi|DEL
Mumbaj|Mumbai|IN|Mumbai|BOM
Male|Male|MV||MLE
Bangkok|Bangkok|TH||BKK
Puket|Phuket|TH|Phuket|HKT
Singapur|Singapore|SG|Singapore|SIN
Kuala Lumpur|Kuala Lumpur|MY||KUL
Džakarta|Jakarta|ID|Jakarta|CGK
Bali|Denpasar|ID|Denpasar|DPS
Hanoj|Hanoi|VN|Hanoi|HAN
Manila|Manila|PH||MNL
Hong Kong|Hong Kong|HK||HKG
Peking|Beijing|CN|Beijing|PEK
Šangaj|Shanghai|CN|Shanghai|PVG
Seul|Seoul|KR|Seoul|ICN
Tokio|Tokyo|JP|Tokyo|NRT,HND
Osaka|Osaka|JP||KIX
Sidnej|Sydney|AU|Sydney|SYD
Melburn|Melbourne|AU|Melbourne|MEL
Brizbejn|Brisbane|AU|Brisbane|BNE
Pert|Perth|AU|Perth|PER
Okland|Auckland|NZ|Auckland|AKL
""".strip().splitlines()

wanted = {tuple(l.split("|")[1:3]) for l in CITIES}
js = """const c=require('all-the-cities');const cc=new Set(%s);
console.log(JSON.stringify(c.filter(x=>cc.has(x.country)).map(x=>[x.name,x.country,x.population,x.loc.coordinates[1],x.loc.coordinates[0]])))""" % json.dumps(sorted({w[1] for w in wanted}))
rows = json.loads(subprocess.run(["node", "-e", js], cwd=sys.argv[1], capture_output=True, text=True, check=True).stdout)
best = {}
for n, c, pop, lat, lon in rows:
    if (n, c) not in best or pop > best[n, c][0]: best[n, c] = (pop, lat, lon)
air = {a["iata"]: a for a in json.load(open(os.path.join(NM, "airport-data", "airports.json"))) if a.get("iata")}
AIR_EXTRA = {"TZL": (44.4587, 18.7248), "BER": (52.3667, 13.5033), "KEF": (63.985, -22.6056), "IST": (41.2753, 28.7519), "DSS": (14.67, -17.0733),
             "DOH": (25.2731, 51.6081)}
out, missing = [], []
for l in CITIES:
    name, gn, cc, alt, iata = l.split("|")
    if (gn, cc) not in best: missing.append((gn, cc)); continue
    _, lat, lon = best[gn, cc]
    out.append(f"C;{name};{alt};{cc};{lat:.4f};{lon:.4f}")
    for code in filter(None, iata.split(",")):
        if code in AIR_EXTRA: la, lo = AIR_EXTRA[code]
        elif code in air: la, lo = float(air[code]["latitude"]), float(air[code]["longitude"])
        else: missing.append(code); continue
        if abs(la - lat) > 1.3 or abs(lo - lon) > 2.2: missing.append((code, name, la, lo, lat, lon))
        out.append(f"A;{code};{name};{cc};{la:.4f};{lo:.4f}")
with open(os.path.join(OUT, "places.csv"), "w", encoding="utf-8", newline="\n") as f:
    f.write("# vrsta;ime;ostala imena ili grad;drzava;sirina;duzina  (C = grad, A = aerodrom)\n")
    f.write("# Gradovi: GeoNames.org (CC BY 4.0). Aerodromi: OpenFlights.org (ODbL).\n")
    f.write("\n".join(out) + "\n")
print("mjesta:", len(out), "nedostaje:", missing)
