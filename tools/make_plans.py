#!/usr/bin/env python3
"""Iz res/data/schema.sql pravi prazan plan (empty.db) i primjer (example.db)."""
import os, sqlite3
DATA = os.path.join(os.path.dirname(__file__), "..", "res", "data")
schema = open(os.path.join(DATA, "schema.sql"), encoding="utf-8").read()
places = {}
for line in open(os.path.join(DATA, "places.csv"), encoding="utf-8"):
    f = line.strip().split(";")
    if f[0] == "C": places[f[1]] = (f[3], float(f[4]), float(f[5]))

def create(name):
    path = os.path.join(DATA, name)
    if os.path.exists(path): os.remove(path)
    db = sqlite3.connect(path)
    db.executescript(schema)
    db.execute("INSERT INTO plan_info VALUES (1)")
    return db

db = create("empty.db"); db.commit(); db.execute("VACUUM"); db.close()

# Izmisljeni podaci: sluze samo da se aplikacija moze isprobati odmah nakon instalacije
db = create("example.db")
for i, (name, night) in enumerate([("Berlin", 6500), ("Beč", 7000), ("Rim", 7800), ("Istanbul", 4200), ("Bari", 6000), ("Njujork", 14000)], 1):
    cc, lat, lon = places[name]
    db.execute("INSERT INTO city VALUES (?,?,?,?,?,?,1,'')", (i, name, cc, night, lat, lon))
T = [  # grad, smjer, tip, polaziste, odrediste, datum, cijena, dodatno, napomena
 (1,0,0,"Sarajevo SJJ","Berlin BER","2027-04-09",5900,2500,"kofer 10 kg"),
 (1,0,0,"Tuzla TZL","Berlin BER","2027-04-10",2999,1800,""),
 (1,0,1,"Sarajevo","Berlin ZOB","2027-04-08",7500,0,"noćna vožnja"),
 (1,1,0,"Berlin BER","Sarajevo SJJ","2027-04-14",6400,2500,"kofer 10 kg"),
 (1,1,0,"Berlin BER","Tuzla TZL","2027-04-17",3499,1800,""),
 (2,0,0,"Sarajevo SJJ","Beč VIE","2027-04-09",8900,0,""),
 (2,0,1,"Sarajevo","Beč Erdberg","2027-04-09",4500,200,""),
 (2,1,0,"Beč VIE","Sarajevo SJJ","2027-04-12",9500,0,""),
 (2,1,1,"Beč Erdberg","Sarajevo","2027-04-13",4500,200,""),
 (3,0,0,"Sarajevo SJJ","Rim FCO","2027-04-15",7200,2000,""),
 (3,1,0,"Rim CIA","Sarajevo SJJ","2027-04-19",6800,2000,""),
 (4,0,0,"Sarajevo SJJ","Istanbul SAW","2027-04-20",8100,0,""),
 (4,1,0,"Istanbul SAW","Sarajevo SJJ","2027-04-26",8800,0,""),
 (5,0,3,"Dubrovnik","Bari","2027-04-22",5500,3000,"trajekt, dodatno autobus do Dubrovnika"),
 (5,1,3,"Bari","Dubrovnik","2027-04-26",5500,3000,"trajekt, dodatno autobus od Dubrovnika"),
 (6,0,0,"Sarajevo SJJ","Njujork JFK","2027-05-03",41000,6000,"presjedanje u Istanbulu"),
 (6,1,0,"Njujork JFK","Sarajevo SJJ","2027-05-10",43500,6000,"presjedanje u Istanbulu")]
for i, t in enumerate(T, 1): db.execute("INSERT INTO transport VALUES (?,?,?,?,?,?,?,?,?,?)", (i, *t))
S = [(1,"Hostel Mitte",3900,"zajednička soba"),(1,"Hotel Kreuzberg",8200,"doručak uključen"),
     (2,"Apartman Favoriten",6100,""),(3,"B&B Termini",7400,"")]
for i, s in enumerate(S, 1): db.execute("INSERT INTO stay VALUES (?,?,?,?,?)", (i, *s))
X = [  # grad, smjestaj, upotreba, tip, stanica, linija, cijena, voznja, cekanje, vozila, napomena
 (1,0,0,3,"BER","FEX",440,30,12,1,""),
 (1,1,0,0,"BER","X7 + U7",440,48,14,2,""),
 (1,0,0,4,"BER","",5200,40,3,1,""),
 (1,0,0,1,"Berlin ZOB","U2",350,25,5,1,""),
 (2,0,0,3,"VIE","S7",510,25,15,1,""),
 (2,0,0,1,"Beč Erdberg","U3",320,15,4,1,""),
 (3,0,1,3,"FCO","Leonardo Express",1400,32,10,1,""),
 (3,0,2,0,"CIA","",600,40,20,1,""),
 (4,0,0,0,"SAW","",550,90,20,1,"")]
for i, x in enumerate(X, 1): db.execute("INSERT INTO transfer VALUES (?,?,?,?,?,?,?,?,?,?,?,?)", (i, *x))
db.execute("INSERT INTO favorite VALUES (2,5,1)")
db.commit(); db.execute("VACUUM"); db.close()
print("ok")
