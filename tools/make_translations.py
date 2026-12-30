#!/usr/bin/env python3
"""Pravi res/tr/main_XX.xml iz tabele ispod. Tekst se mijenja ovdje, pa se skripta ponovo pokrene.
Red: kljuc | BA | EN | DE | FR | SE | LV. Oznaka \\n je novi red."""
import os, re, sys
from xml.sax.saxutils import escape
LANGS = ["BA", "EN", "DE", "FR", "SE", "LV"]
TABLE = r"""
appTitle|Flight Planner|Flight Planner|Flight Planner|Flight Planner|Flight Planner|Flight Planner
menuApp|Aplikacija|Application|Anwendung|Application|Program|Lietotne
menuPlan|Plan|Plan|Plan|Plan|Plan|Plāns
menuView|Prikaz|View|Ansicht|Affichage|Visa|Skats
menuExchange|Izvoz i uvoz|Export and import|Export und Import|Export et import|Export och import|Eksports un imports
menuHelp|Pomoć|Help|Hilfe|Aide|Hjälp|Palīdzība
settings|Postavke|Settings|Einstellungen|Paramètres|Inställningar|Iestatījumi
quit|Izlaz|Quit|Beenden|Quitter|Avsluta|Iziet
planNew|Novi plan|New plan|Neuer Plan|Nouveau plan|Ny plan|Jauns plāns
planOpen|Otvori plan|Open plan|Plan öffnen|Ouvrir un plan|Öppna plan|Atvērt plānu
planSaveAs|Sačuvaj plan kao|Save plan as|Plan speichern unter|Enregistrer le plan sous|Spara plan som|Saglabāt plānu kā
planExample|Otvori primjer|Open example|Beispiel öffnen|Ouvrir l'exemple|Öppna exempel|Atvērt piemēru
tbNew|Novi|New|Neu|Nouveau|Ny|Jauns
tbOpen|Otvori|Open|Öffnen|Ouvrir|Öppna|Atvērt
tbSaveAs|Sačuvaj kao|Save as|Speichern unter|Enregistrer sous|Spara som|Saglabāt kā
tbPDF|PDF|PDF|PDF|PDF|PDF|PDF
open|Otvori|Open|Öffnen|Ouvrir|Öppna|Atvērt
cities|Gradovi|Cities|Städte|Villes|Städer|Pilsētas
transport|Prevoz|Transport|Anreise|Transport|Transport|Transports
stays|Smještaji|Stays|Unterkünfte|Hébergements|Boenden|Naktsmītnes
transfers|Lokalni prevoz|Local transfers|Nahverkehr|Transferts locaux|Lokala transfer|Transfēri
trips|Putovanja|Trips|Reisen|Voyages|Resor|Ceļojumi
map|Karta|Map|Karte|Carte|Karta|Karte
calendar|Kalendar|Calendar|Kalender|Calendrier|Kalender|Kalendārs
tripPDF|Izvještaj o putovanju (PDF)|Trip report (PDF)|Reisebericht (PDF)|Rapport de voyage (PDF)|Reserapport (PDF)|Ceļojuma pārskats (PDF)
mapPDF|Karta kao PDF|Map as PDF|Karte als PDF|Carte en PDF|Karta som PDF|Karte PDF formātā
exportTrips|Izvezi rezultate pretrage (CSV)|Export search results (CSV)|Suchergebnisse exportieren (CSV)|Exporter les résultats (CSV)|Exportera sökresultat (CSV)|Eksportēt rezultātus (CSV)
exportTransports|Izvezi prevoz (CSV)|Export transport (CSV)|Verbindungen exportieren (CSV)|Exporter les transports (CSV)|Exportera transport (CSV)|Eksportēt transportu (CSV)
planMine|Otvori moj plan|Open my plan|Meinen Plan öffnen|Ouvrir mon plan|Öppna min plan|Atvērt manu plānu
copyPlan|Kopiraj kod plana|Copy plan code|Plancode kopieren|Copier le code du plan|Kopiera plankod|Kopēt plāna kodu
copyTrip|Kopiraj kod izabranog putovanja|Copy selected trip code|Code der gewählten Reise kopieren|Copier le code du voyage choisi|Kopiera kod för vald resa|Kopēt izvēlētā ceļojuma kodu
pasteCode|Uvezi iz koda|Import from code|Aus Code importieren|Importer depuis un code|Importera från kod|Importēt no koda
pasteCodeSave|Sačuvaj primljeni plan kao|Save the received plan as|Erhaltenen Plan speichern unter|Enregistrer le plan reçu sous|Spara mottagen plan som|Saglabāt saņemto plānu kā
codeCopied|Kod je kopiran|Code copied|Code kopiert|Code copié|Koden är kopierad|Kods nokopēts
codeCopiedInfo|Zalijepi ga u poruku. Primalac kopira tu poruku i u meniju Izvoz i uvoz bira Uvezi iz koda.\nBroj znakova:|Paste it into a message. The recipient copies that message and picks Import from code in the Export and import menu.\nCharacters:|Füge ihn in eine Nachricht ein. Der Empfänger kopiert sie und wählt im Menü Export und Import den Punkt Aus Code importieren.\nZeichen:|Collez-le dans un message. Le destinataire copie ce message et choisit Importer depuis un code dans le menu Export et import.\nCaractères :|Klistra in den i ett meddelande. Mottagaren kopierar det och väljer Importera från kod i menyn Export och import.\nTecken:|Ielīmē to ziņā. Saņēmējs nokopē ziņu un izvēlnē Eksports un imports izvēlas Importēt no koda.\nRakstzīmes:
codeHint|Zalijepi primljenu poruku ili sam kod (Ctrl+V):|Paste the received message or the code itself (Ctrl+V):|Erhaltene Nachricht oder nur den Code einfügen (Strg+V):|Collez le message reçu ou le code seul (Ctrl+V) :|Klistra in meddelandet eller bara koden (Ctrl+V):|Ielīmē saņemto ziņu vai tikai kodu (Ctrl+V):
errCode|Kod nije ispravan ili nije cijeli. Počinje sa PLAN1-.|The code is invalid or incomplete. It starts with PLAN1-.|Der Code ist ungültig oder unvollständig. Er beginnt mit PLAN1-.|Le code est invalide ou incomplet. Il commence par PLAN1-.|Koden är ogiltig eller ofullständig. Den börjar med PLAN1-.|Kods ir nederīgs vai nepilnīgs. Tas sākas ar PLAN1-.
importTransports|Uvezi prevoz (CSV)|Import transport (CSV)|Verbindungen importieren (CSV)|Importer des transports (CSV)|Importera transport (CSV)|Importēt transportu (CSV)
guide|Uputstvo|Guide|Anleitung|Guide|Guide|Pamācība
helpTitle|Kako se koristi Flight Planner|How to use Flight Planner|So funktioniert Flight Planner|Utiliser Flight Planner|Så används Flight Planner|Kā lietot Flight Planner
helpInfo|Klikni karticu da otvoriš taj ekran.|Click a card to open that screen.|Klicke auf eine Karte, um den Bereich zu öffnen.|Cliquez sur une carte pour ouvrir l'écran.|Klicka på ett kort för att öppna skärmen.|Noklikšķini uz kartītes, lai atvērtu ekrānu.
helpBasic|Osnovni koraci|Basic steps|Grundschritte|Étapes de base|Grundsteg|Pamata soļi
helpOptional|Po želji|Optional|Optional|Facultatif|Valfritt|Pēc izvēles
helpView|Pregled i dijeljenje|Viewing and sharing|Ansehen und teilen|Aperçu et partage|Visa och dela|Skatīt un dalīties
helpCities|Izaberi grad iz kataloga, upiši okvirnu cijenu noćenja i klikni Dodaj. Kolona Stanje pokazuje šta gradu još nedostaje.|Pick a city from the catalogue, enter an approximate price per night and click Add. The Status column shows what the city still needs.|Wähle eine Stadt aus dem Katalog, gib einen ungefähren Preis pro Nacht ein und klicke auf Hinzufügen. Die Spalte Status zeigt, was noch fehlt.|Choisissez une ville du catalogue, saisissez un prix approximatif par nuit et cliquez sur Ajouter. La colonne État indique ce qui manque.|Välj en stad ur katalogen, ange ett ungefärligt pris per natt och klicka på Lägg till. Kolumnen Status visar vad som saknas.|Izvēlies pilsētu no kataloga, ievadi aptuveno nakts cenu un noklikšķini uz Pievienot. Kolonna Statuss rāda, kā vēl trūkst.
helpTransport|Unesi cijenu i datum polaska i povratka. Od i Do se popune sami, a mijenjaš ih samo ako ideš preko drugog aerodroma ili stanice.|Enter the price and date of the outbound and return trip. From and To fill in by themselves; change them only for another airport or station.|Gib Preis und Datum von Hin- und Rückfahrt ein. Von und Nach werden automatisch ausgefüllt; ändere sie nur bei einem anderen Flughafen oder Bahnhof.|Saisissez le prix et la date de l'aller et du retour. De et À se remplissent seuls ; modifiez-les seulement pour un autre aéroport ou une autre gare.|Ange pris och datum för ut- och hemresa. Från och Till fylls i automatiskt; ändra bara för en annan flygplats eller station.|Ievadi cenu un datumu turp un atpakaļ. No un Uz aizpildās paši; maini tos tikai citai lidostai vai stacijai.
helpTrips|Aplikacija spoji svaki polazak sa svakim povratkom i poreda putovanja po cijeni ili dužini. Klikni red da vidiš troškove. Putovanje možeš označiti kao omiljeno ili sačuvati kao PDF.|The app pairs every outbound with every return and sorts the trips by price or length. Click a row to see the costs. You can mark a trip as a favourite or save it as a PDF.|Die App kombiniert jede Hinfahrt mit jeder Rückfahrt und sortiert nach Preis oder Dauer. Klicke auf eine Zeile für die Kosten. Reisen lassen sich als Favorit markieren oder als PDF speichern.|L'application combine chaque aller avec chaque retour et trie par prix ou durée. Cliquez sur une ligne pour voir les coûts. Un voyage peut être mis en favori ou enregistré en PDF.|Appen parar ihop varje utresa med varje hemresa och sorterar efter pris eller längd. Klicka på en rad för kostnaderna. En resa kan markeras som favorit eller sparas som PDF.|Lietotne savieno katru braucienu turp ar katru atpakaļ un kārto pēc cenas vai ilguma. Noklikšķini uz rindas, lai redzētu izmaksas. Ceļojumu var atzīmēt kā iecienītu vai saglabāt PDF.
helpStays|Po želji dodaj konkretne hotele ili hostele. Kad postoje, koriste se umjesto okvirne cijene noćenja, i to najjeftiniji.|Optionally add specific hotels or hostels. When present, the cheapest one replaces the approximate price per night.|Optional kannst du konkrete Hotels oder Hostels hinzufügen. Dann ersetzt das günstigste den ungefähren Preis pro Nacht.|Ajoutez si vous voulez des hôtels ou auberges précis. Le moins cher remplace alors le prix approximatif.|Lägg till specifika hotell eller vandrarhem om du vill. Det billigaste ersätter då det ungefärliga priset.|Ja vēlies, pievieno konkrētas viesnīcas vai hosteļus. Tad lētākais aizstāj aptuveno nakts cenu.
helpTransfers|Po želji dodaj put od aerodroma do smještaja, npr. autobus 559, s cijenom, vožnjom i čekanjem. Biraš šta je važnije: cijena, čekanje ili broj vozila.|Optionally add the way from the airport to the stay, e.g. bus 559, with price, travel and waiting time. Choose what matters more: price, waiting or number of vehicles.|Optional kannst du den Weg vom Flughafen zur Unterkunft eintragen, z. B. Bus 559, mit Preis, Fahrt- und Wartezeit. Du wählst, was wichtiger ist: Preis, Warten oder Umstiege.|Ajoutez si vous voulez le trajet de l'aéroport au logement, p. ex. bus 559, avec prix, durée et attente. Choisissez la priorité : prix, attente ou nombre de véhicules.|Lägg till resan från flygplatsen till boendet om du vill, t.ex. buss 559, med pris, restid och väntetid. Välj vad som är viktigast: pris, väntan eller antal fordon.|Ja vēlies, pievieno ceļu no lidostas līdz naktsmītnei, piem., 559. autobuss, ar cenu, laiku un gaidīšanu. Izvēlies svarīgāko: cena, gaidīšana vai transportlīdzekļu skaits.
helpMap|Prikazuje izabrano putovanje. Točkić miša približava, vučenje pomjera kartu, a Pokreni animaciju prikazuje put korak po korak.|Shows the selected trip. The mouse wheel zooms, dragging moves the map, and the animation plays the trip step by step.|Zeigt die gewählte Reise. Mausrad zoomt, Ziehen verschiebt die Karte, und die Animation spielt die Reise Schritt für Schritt ab.|Affiche le voyage choisi. La molette zoome, glisser déplace la carte et l'animation montre le voyage étape par étape.|Visar vald resa. Mushjulet zoomar, dra flyttar kartan och animationen spelar upp resan steg för steg.|Rāda izvēlēto ceļojumu. Peles ritenis tuvina, vilkšana pārvieto karti, un animācija rāda ceļu soli pa solim.
helpCalendar|Pokazuje kojim danima imaš prevoz i koliko traje izabrano putovanje. Klikni dan da vidiš šta tada polazi.|Shows the days with transport and the length of the selected trip. Click a day to see what departs then.|Zeigt die Tage mit Verbindungen und die Dauer der gewählten Reise. Klicke auf einen Tag, um die Abfahrten zu sehen.|Montre les jours avec transport et la durée du voyage choisi. Cliquez sur un jour pour voir les départs.|Visar dagar med transport och hur länge vald resa varar. Klicka på en dag för att se avgångarna.|Rāda dienas ar transportu un izvēlētā ceļojuma ilgumu. Noklikšķini uz dienas, lai redzētu, kas tad izbrauc.
shareTitle|Podijeli plan|Share a plan|Plan teilen|Partager un plan|Dela en plan|Kopīgo plānu
helpShare|U meniju Izvoz i uvoz izaberi Kopiraj kod plana i pošalji ga porukom. Primalac izabere Uvezi iz koda i plan mu se otvori kao poseban.|In the Export and import menu choose Copy plan code and send it in a message. The recipient chooses Import from code and it opens as a separate plan.|Wähle im Menü Export und Import den Punkt Plancode kopieren und schicke ihn per Nachricht. Der Empfänger wählt Aus Code importieren und erhält einen eigenen Plan.|Dans le menu Export et import, choisissez Copier le code du plan et envoyez-le. Le destinataire choisit Importer depuis un code et le plan s'ouvre séparément.|Välj Kopiera plankod i menyn Export och import och skicka den. Mottagaren väljer Importera från kod och får en egen plan.|Izvēlnē Eksports un imports izvēlies Kopēt plāna kodu un nosūti to. Saņēmējs izvēlas Importēt no koda, un plāns atveras atsevišķi.
aboutLine|Flight Planner 1.0  ·  Projekat iz predmeta PZI  ·  Autor: Vedad Kozica, AE2|Flight Planner 1.0  ·  Project for the course PZI  ·  Author: Vedad Kozica, AE2|Flight Planner 1.0  ·  Projekt für das Fach PZI  ·  Autor: Vedad Kozica, AE2|Flight Planner 1.0  ·  Projet pour le cours PZI  ·  Auteur : Vedad Kozica, AE2|Flight Planner 1.0  ·  Projekt i kursen PZI  ·  Författare: Vedad Kozica, AE2|Flight Planner 1.0  ·  Projekts kursā PZI  ·  Autors: Vedad Kozica, AE2
about|O aplikaciji|About|Über das Programm|À propos|Om programmet|Par lietotni
language|Jezik|Language|Sprache|Langue|Språk|Valoda
homeCity|Moj grad|Home city|Heimatort|Ville de départ|Hemort|Mana pilsēta
homeCityTT|Predlaže se kao polazište pri unosu prevoza|Suggested as the starting point when entering transport|Wird bei der Eingabe als Startort vorgeschlagen|Proposée comme point de départ lors de la saisie|Föreslås som startort när transport anges|Tiek piedāvāta kā sākumpunkts, ievadot transportu
toolbarLabels|Prikaži natpise na alatnoj traci|Show toolbar labels|Beschriftung der Symbolleiste anzeigen|Afficher les libellés de la barre d'outils|Visa text i verktygsfältet|Rādīt rīkjoslas uzrakstus
restartTitle|Jezik je promijenjen|Language changed|Sprache geändert|Langue modifiée|Språket har ändrats|Valoda mainīta
restartInfo|Novi jezik se vidi nakon ponovnog pokretanja. Pokrenuti sada?|The new language appears after a restart. Restart now?|Die neue Sprache wird nach einem Neustart angezeigt. Jetzt neu starten?|La nouvelle langue s'affiche après un redémarrage. Redémarrer maintenant ?|Det nya språket visas efter omstart. Starta om nu?|Jaunā valoda būs redzama pēc restartēšanas. Restartēt tagad?
restartYes|Pokreni ponovo|Restart|Neu starten|Redémarrer|Starta om|Restartēt
restartNo|Kasnije|Later|Später|Plus tard|Senare|Vēlāk
btnAdd|Dodaj|Add|Hinzufügen|Ajouter|Lägg till|Pievienot
btnAddTT|Dodaje novi zapis s podacima iz forme|Adds a new record with the data in the form|Fügt einen neuen Eintrag mit den Formulardaten hinzu|Ajoute une entrée avec les données du formulaire|Lägger till en ny post med uppgifterna i formuläret|Pievieno jaunu ierakstu ar formas datiem
newRow|+ Novi unos|+ New entry|+ Neuer Eintrag|+ Ajouter|+ Ny post|+ Jauns
btnUpdate|Sačuvaj izmjenu|Save change|Änderung speichern|Enregistrer la modification|Spara ändring|Saglabāt izmaiņas
btnUpdateTT|Mijenja zapis izabran u tabeli|Changes the record selected in the table|Ändert den in der Tabelle gewählten Eintrag|Modifie l'entrée choisie dans le tableau|Ändrar posten som är vald i tabellen|Maina tabulā izvēlēto ierakstu
btnDelete|Obriši|Delete|Löschen|Supprimer|Ta bort|Dzēst
btnDeleteTT|Briše zapis izabran u tabeli|Deletes the record selected in the table|Löscht den in der Tabelle gewählten Eintrag|Supprime l'entrée choisie dans le tableau|Tar bort posten som är vald i tabellen|Dzēš tabulā izvēlēto ierakstu
btnClear|Očisti formu|Clear form|Formular leeren|Vider le formulaire|Rensa formuläret|Notīrīt formu
btnClearTT|Prazni polja za novi unos|Empties the fields for a new entry|Leert die Felder für eine neue Eingabe|Vide les champs pour une nouvelle saisie|Tömmer fälten för en ny post|Iztukšo laukus jaunam ierakstam
statusAdded|Zapis je dodan.|Record added.|Eintrag hinzugefügt.|Entrée ajoutée.|Posten har lagts till.|Ieraksts pievienots.
statusUpdated|Izmjena je sačuvana.|Change saved.|Änderung gespeichert.|Modification enregistrée.|Ändringen har sparats.|Izmaiņas saglabātas.
statusDeleted|Zapis je obrisan.|Record deleted.|Eintrag gelöscht.|Entrée supprimée.|Posten har tagits bort.|Ieraksts dzēsts.
deleteTitle|Obrisati zapis?|Delete record?|Eintrag löschen?|Supprimer l'entrée ?|Ta bort posten?|Dzēst ierakstu?
deleteInfo|Brisanje se ne može poništiti.|This cannot be undone.|Das kann nicht rückgängig gemacht werden.|Cette action est irréversible.|Detta kan inte ångras.|To nevar atsaukt.
deleteCityInfo|Brišu se i sav prevoz, smještaji i lokalni prevoz za ovaj grad. Brisanje se ne može poništiti.|All transport, stays and local transfers for this city are deleted too. This cannot be undone.|Alle Verbindungen, Unterkünfte und der Nahverkehr dieser Stadt werden ebenfalls gelöscht. Das kann nicht rückgängig gemacht werden.|Les transports, hébergements et transferts locaux de cette ville sont aussi supprimés. Cette action est irréversible.|All transport, alla boenden och lokala transfer för staden tas också bort. Detta kan inte ångras.|Tiks dzēsts arī viss šīs pilsētas transports, naktsmītnes un vietējais transports. To nevar atsaukt.
deleteStayInfo|Briše se i lokalni prevoz vezan za ovaj smještaj. Brisanje se ne može poništiti.|Local transfers linked to this stay are deleted too. This cannot be undone.|Der mit dieser Unterkunft verknüpfte Nahverkehr wird ebenfalls gelöscht. Das kann nicht rückgängig gemacht werden.|Les transferts liés à cet hébergement sont aussi supprimés. Cette action est irréversible.|Lokala transfer som hör till boendet tas också bort. Detta kan inte ångras.|Tiks dzēsts arī ar šo naktsmītni saistītais vietējais transports. To nevar atsaukt.
errDatabase|Izmjena nije upisana u bazu.|The change was not written to the database.|Die Änderung wurde nicht in die Datenbank geschrieben.|La modification n'a pas été écrite dans la base.|Ändringen skrevs inte till databasen.|Izmaiņas netika ierakstītas datubāzē.
errName|Unesi naziv.|Enter a name.|Bitte einen Namen eingeben.|Saisissez un nom.|Ange ett namn.|Ievadi nosaukumu.
errCityExists|Taj grad je već u planu.|That city is already in the plan.|Diese Stadt ist bereits im Plan.|Cette ville est déjà dans le plan.|Staden finns redan i planen.|Šī pilsēta jau ir plānā.
errNoCity|Prvo dodaj grad na ekranu Gradovi.|First add a city on the Cities screen.|Zuerst unter Städte eine Stadt hinzufügen.|Ajoutez d'abord une ville dans l'écran Villes.|Lägg först till en stad under Städer.|Vispirms pievieno pilsētu sadaļā Pilsētas.
errPlaces|Unesi polazište i odredište.|Enter the origin and the destination.|Start und Ziel eingeben.|Saisissez le départ et l'arrivée.|Ange startplats och mål.|Ievadi sākumpunktu un galamērķi.
errDate|Unesi ispravan datum.|Enter a valid date.|Gib ein gültiges Datum ein.|Saisissez une date valide.|Ange ett giltigt datum.|Ievadi derīgu datumu.
errPrice|Cijena karte mora biti veća od nule.|The ticket price must be greater than zero.|Der Ticketpreis muss größer als null sein.|Le prix du billet doit être supérieur à zéro.|Biljettpriset måste vara större än noll.|Biļetes cenai jābūt lielākai par nulli.
errMinutes|Unesi trajanje vožnje u minutama.|Enter the travel time in minutes.|Fahrzeit in Minuten eingeben.|Saisissez la durée du trajet en minutes.|Ange restiden i minuter.|Ievadi brauciena ilgumu minūtēs.
errNights|Najmanji broj noćenja je veći od najvećeg.|The minimum number of nights is greater than the maximum.|Die Mindestanzahl der Nächte ist größer als die Höchstanzahl.|Le minimum de nuits dépasse le maximum.|Minsta antal nätter är större än högsta.|Minimālais nakšu skaits pārsniedz maksimālo.
errDateRange|Najkasniji povratak mora biti poslije najranijeg polaska.|The latest return must be after the earliest departure.|Die späteste Rückreise muss nach der frühesten Hinreise liegen.|Le retour au plus tard doit suivre le départ au plus tôt.|Senaste hemresa måste vara efter tidigaste utresa.|Vēlākajai atgriešanās reizei jābūt pēc agrākās izbraukšanas.
errOpenTitle|Plan nije otvoren|The plan was not opened|Der Plan wurde nicht geöffnet|Le plan n'a pas été ouvert|Planen öppnades inte|Plāns netika atvērts
errOpenInfo|Datoteka nije plan ove aplikacije ili se ne može čitati.|The file is not a plan of this application or cannot be read.|Die Datei ist kein Plan dieses Programms oder nicht lesbar.|Le fichier n'est pas un plan de cette application ou est illisible.|Filen är inte en plan för programmet eller kan inte läsas.|Fails nav šīs lietotnes plāns vai to nevar nolasīt.
typePlan|Plan putovanja|Travel plan|Reiseplan|Plan de voyage|Reseplan|Ceļojuma plāns
typeCSV|CSV tabela|CSV table|CSV-Tabelle|Tableau CSV|CSV-tabell|CSV tabula
typePDF|PDF dokument|PDF document|PDF-Dokument|Document PDF|PDF-dokument|PDF dokuments
errSaveFile|Datoteka nije sačuvana|The file was not saved|Die Datei wurde nicht gespeichert|Le fichier n'a pas été enregistré|Filen sparades inte|Fails netika saglabāts
fileSaved|Datoteka je sačuvana|File saved|Datei gespeichert|Fichier enregistré|Filen har sparats|Fails saglabāts
importedRows|Dodano opcija prevoza:|Transport options added:|Hinzugefügte Verbindungen:|Transports ajoutés :|Tillagda transportalternativ:|Pievienoti transporta varianti:
importBadLines|Preskočeni neispravni redovi:|Skipped invalid lines:|Übersprungene ungültige Zeilen:|Lignes invalides ignorées :|Överhoppade ogiltiga rader:|Izlaistas nederīgas rindas:
step1|Korak 1 od 3: izaberi grad iz kataloga, upiši cijenu noćenja i klikni Dodaj.|Step 1 of 3: pick a city from the catalogue, enter the price per night and click Add.|Schritt 1 von 3: Stadt aus dem Katalog wählen, Preis pro Nacht eingeben und auf Hinzufügen klicken.|Étape 1 sur 3 : choisissez une ville du catalogue, saisissez le prix par nuit et cliquez sur Ajouter.|Steg 1 av 3: välj en stad i katalogen, ange pris per natt och klicka på Lägg till.|1. solis no 3: izvēlies pilsētu katalogā, ievadi nakts cenu un spied Pievienot.
step2|Korak 2 od 3: u Prevozu dodaj polazak i povratak za svoj grad.|Step 2 of 3: under Transport, add an outbound and a return option for your city.|Schritt 2 von 3: unter Anreise Hin- und Rückfahrt für die Stadt hinzufügen.|Étape 2 sur 3 : dans Transport, ajoutez un aller et un retour pour la ville.|Steg 2 av 3: lägg till en ut- och en hemresa under Transport.|2. solis no 3: sadaļā Transports pievieno braucienu turp un atpakaļ.
step3|Korak 3 od 3: uporedi prijedloge u Putovanjima. Dodaj još gradova ili opcija za više izbora.|Step 3 of 3: compare the suggestions under Trips. Add more cities or options for more choice.|Schritt 3 von 3: Vorschläge unter Reisen vergleichen. Mehr Städte oder Optionen ergeben mehr Auswahl.|Étape 3 sur 3 : comparez les propositions dans Voyages. Ajoutez des villes ou des options pour plus de choix.|Steg 3 av 3: jämför förslagen under Resor. Fler städer eller alternativ ger mer att välja på.|3. solis no 3: salīdzini piedāvājumus sadaļā Ceļojumi. Vairāk pilsētu dod plašāku izvēli.
openCities|Otvori Gradove|Open Cities|Städte öffnen|Ouvrir Villes|Öppna Städer|Atvērt Pilsētas
openTransport|Otvori Prevoz|Open Transport|Anreise öffnen|Ouvrir Transport|Öppna Transport|Atvērt Transportu
openTrips|Otvori Putovanja|Open Trips|Reisen öffnen|Ouvrir Voyages|Öppna Resor|Atvērt Ceļojumus
guideTitle|Do prvog prijedloga u 3 koraka|Your first suggestion in 3 steps|In 3 Schritten zum ersten Vorschlag|Première proposition en 3 étapes|Första förslaget i 3 steg|Pirmais piedāvājums 3 soļos
guideStep1|Dodaj grad|Add a city|Stadt hinzufügen|Ajouter une ville|Lägg till en stad|Pievieno pilsētu
guideInfo1|Gradovi: izaberi iz kataloga i upiši cijenu noćenja|Cities: pick from the catalogue, enter a price per night|Städte: aus dem Katalog wählen, Preis pro Nacht eingeben|Villes : choisir dans le catalogue, saisir le prix par nuit|Städer: välj i katalogen och ange pris per natt|Pilsētas: izvēlies katalogā un ievadi nakts cenu
guideStep2|Dodaj polazak i povratak|Add an outbound and a return option|Hin- und Rückfahrt hinzufügen|Ajouter un aller et un retour|Lägg till ut- och hemresa|Pievieno braucienu turp un atpakaļ
guideInfo2|Prevoz: oba se unose odjednom|Transport: both are entered at once|Anreise: beide werden zusammen eingegeben|Transport : les deux se saisissent ensemble|Transport: båda anges samtidigt|Transports: abus ievada reizē
guideStep3|Uporedi putovanja|Compare the trips|Reisen vergleichen|Comparer les voyages|Jämför resorna|Salīdzini ceļojumus
guideInfo3|Ovdje se pojave prijedlozi, od najjeftinijeg|Suggestions appear here, cheapest first|Vorschläge erscheinen hier, der günstigste zuerst|Les propositions apparaissent ici, la moins chère d'abord|Förslagen visas här, billigast först|Piedāvājumi parādās šeit, lētākais pirmais
cityStatus|Stanje|Status|Status|État|Status|Statuss
placeFrom|Od (aerodrom, stanica)|From (airport, station)|Von (Flughafen, Bahnhof)|De (aéroport, gare)|Från (flygplats, station)|No (lidosta, stacija)
placeTo|Do (aerodrom, stanica)|To (airport, station)|Nach (Flughafen, Bahnhof)|À (aéroport, gare)|Till (flygplats, station)|Uz (lidosta, stacija)
routePlaceTT|Tačno mjesto polaska ili dolaska, npr. Berlin BER. Može biti i drugi aerodrom, npr. Bergamo za Milano.|Exact departure or arrival place. Usually the city itself, but it can be another airport, e.g. Bergamo for Milan.|Genauer Abfahrts- oder Ankunftsort. Meist die Stadt selbst, manchmal ein anderer Flughafen, z. B. Bergamo für Mailand.|Lieu exact de départ ou d'arrivée. Souvent la ville, parfois un autre aéroport, p. ex. Bergame pour Milan.|Exakt avrese- eller ankomstplats. Oftast staden själv, ibland en annan flygplats, t.ex. Bergamo för Milano.|Precīza izbraukšanas vai ierašanās vieta. Parasti pati pilsēta, dažreiz cita lidosta, piem., Bergamo Milānai.
cityStatusTT|Pokazuje šta gradu još nedostaje. Kombinacija je jedan polazak spojen s jednim povratkom.|Shows what the city still needs. A combination is one outbound option paired with one return option.|Zeigt, was der Stadt noch fehlt. Eine Kombination ist eine Hinfahrt mit einer Rückfahrt.|Indique ce qui manque. Une combinaison associe un aller à un retour.|Visar vad som saknas. En kombination är en utresa med en hemresa.|Rāda, kā vēl trūkst. Kombinācija ir viens brauciens turp ar vienu atpakaļ.
cityReady|Spremno, kombinacija:|Ready, combinations:|Bereit, Kombinationen:|Prêt, combinaisons :|Klart, kombinationer:|Gatavs, kombinācijas:
cityNoPrice|bez cijene noćenja|no price per night|ohne Übernachtungspreis|sans prix par nuit|utan pris per natt|bez nakts cenas
cityNoTransport|Nedostaje prevoz|Transport missing|Anreise fehlt|Transport manquant|Transport saknas|Trūkst transporta
cityNoOutbound|Nedostaje polazak|Outbound option missing|Hinfahrt fehlt|Aller manquant|Utresa saknas|Trūkst brauciena turp
cityNoReturn|Nedostaje povratak|Return option missing|Rückfahrt fehlt|Retour manquant|Hemresa saknas|Trūkst brauciena atpakaļ
cityWrongDates|Svaki povratak je prije polaska|Every return is before departure|Jede Rückfahrt liegt vor der Hinfahrt|Chaque retour précède l'aller|Alla hemresor är före utresan|Visi atpakaļbraucieni ir pirms izbraukšanas
showPosition|Prikaži koordinate (za grad koji nije u katalogu)|Show coordinates (for a city that is not in the catalogue)|Koordinaten anzeigen (für Städte außerhalb des Katalogs)|Afficher les coordonnées (ville absente du catalogue)|Visa koordinater (för städer utanför katalogen)|Rādīt koordinātas (pilsētai ārpus kataloga)
statusNoPosition|Grad je dodan, ali nije u katalogu, pa se bez koordinata ne crta na karti.|City added, but it is not in the catalogue, so without coordinates it is not drawn on the map.|Stadt hinzugefügt. Sie ist nicht im Katalog und erscheint ohne Koordinaten nicht auf der Karte.|Ville ajoutée, mais absente du catalogue : sans coordonnées, elle n'apparaît pas sur la carte.|Staden har lagts till men finns inte i katalogen och ritas inte på kartan utan koordinater.|Pilsēta pievienota, bet tās nav katalogā, tāpēc bez koordinātām tā nav redzama kartē.
statusAddedBoth|Polazak i povratak su dodani.|Outbound and return options added.|Hin- und Rückfahrt hinzugefügt.|Aller et retour ajoutés.|Ut- och hemresa har lagts till.|Braucieni turp un atpakaļ pievienoti.
withReturn|Dodaj i povratak istom rutom|Also add the return on the same route|Rückfahrt auf derselben Strecke mit hinzufügen|Ajouter aussi le retour par le même trajet|Lägg även till hemresan samma väg|Pievienot arī atpakaļceļu pa to pašu maršrutu
returnDate|Datum povratka|Return date|Datum der Rückfahrt|Date du retour|Datum för hemresa|Atpakaļceļa datums
returnTicket|Povratna karta (EUR)|Return ticket (EUR)|Rückfahrticket (EUR)|Billet retour (EUR)|Hemresebiljett (EUR)|Atpakaļceļa biļete (EUR)
returnExtra|Dodatno u povratku (EUR)|Extra on return (EUR)|Zusatzkosten zurück (EUR)|Frais au retour (EUR)|Extra på hemresan (EUR)|Papildus atpakaļ (EUR)
errReturnDate|Povratak ne može biti prije polaska.|The return cannot be before the departure.|Die Rückfahrt kann nicht vor der Hinfahrt liegen.|Le retour ne peut pas précéder l'aller.|Hemresan kan inte vara före utresan.|Atpakaļceļš nevar būt pirms izbraukšanas.
errDuplicate|Ista opcija je već unesena. Za još jedan povratak izaberi smjer Povratak.|The same option already exists. For another return, choose the direction Return.|Diese Option existiert bereits. Für eine weitere Rückfahrt die Richtung Rückfahrt wählen.|Cette option existe déjà. Pour un autre retour, choisissez le sens Retour.|Samma alternativ finns redan. Välj riktningen Hemresa för ännu en hemresa.|Šāda iespēja jau ir. Vēl vienam atpakaļceļam izvēlies atpakaļ virzienu.
city|Grad|City|Stadt|Ville|Stad|Pilsēta
country|Država|Country|Land|Pays|Land|Valsts
note|Napomena|Note|Notiz|Remarque|Anteckning|Piezīme
nightPrice|Cijena noćenja|Price per night|Preis pro Nacht|Prix par nuit|Pris per natt|Nakts cena
nightPriceEUR|Cijena noćenja (EUR)|Price per night (EUR)|Preis pro Nacht (EUR)|Prix par nuit (EUR)|Pris per natt (EUR)|Nakts cena (EUR)
nightPriceTT|Okvirna cijena. Koristi se dok za grad ne uneseš konkretan smještaj.|Approximate price. Used until you enter a specific stay for the city.|Ungefährer Preis. Gilt, bis eine konkrete Unterkunft eingetragen ist.|Prix approximatif, utilisé tant qu'aucun hébergement précis n'est saisi.|Ungefärligt pris. Används tills ett boende har angetts för staden.|Aptuvena cena. Tiek lietota, līdz pilsētai ievadīta konkrēta naktsmītne.
fromCatalog|Iz kataloga|From catalogue|Aus dem Katalog|Du catalogue|Från katalogen|No kataloga
chooseCity|Izaberi grad...|Choose a city...|Stadt wählen...|Choisir une ville...|Välj stad...|Izvēlies pilsētu...
latitude|Geografska širina|Latitude|Breitengrad|Latitude|Latitud|Platums
longitude|Geografska dužina|Longitude|Längengrad|Longitude|Longitud|Garums
showAllCities|Prikaži sve gradove|Show all cities|Alle Städte anzeigen|Afficher toutes les villes|Visa alla städer|Rādīt visas pilsētas
direction|Smjer|Direction|Richtung|Sens|Riktning|Virziens
outbound|Polazak|Outbound|Hinfahrt|Aller|Utresa|Turp
return|Povratak|Return|Rückfahrt|Retour|Hemresa|Atpakaļ
kind|Vrsta|Type|Art|Type|Typ|Veids
plane|Avion|Plane|Flugzeug|Avion|Flyg|Lidmašīna
bus|Autobus|Bus|Bus|Bus|Buss|Autobuss
train|Voz|Train|Zug|Train|Tåg|Vilciens
ship|Brod|Ship|Schiff|Bateau|Båt|Kuģis
metro|Metro|Metro|U-Bahn|Métro|Tunnelbana|Metro
tram|Tramvaj|Tram|Straßenbahn|Tramway|Spårvagn|Tramvajs
taxi|Taksi|Taxi|Taxi|Taxi|Taxi|Taksometrs
walk|Pješke|Walk|Zu Fuß|À pied|Till fots|Kājām
other|Drugo|Other|Sonstiges|Autre|Annat|Cits
colFrom|Polazište|From|Von|De|Från|No
colTo|Odredište|To|Nach|À|Till|Uz
date|Datum|Date|Datum|Date|Datum|Datums
dateFormat|Datum (dd.mm.gggg)|Date (dd.mm.yyyy)|Datum (TT.MM.JJJJ)|Date (jj.mm.aaaa)|Datum (dd.mm.åååå)|Datums (dd.mm.gggg)
dates|Datumi|Dates|Daten|Dates|Datum|Datumi
ticket|Karta|Ticket|Ticket|Billet|Biljett|Biļete
ticketEUR|Cijena karte (EUR)|Ticket price (EUR)|Ticketpreis (EUR)|Prix du billet (EUR)|Biljettpris (EUR)|Biļetes cena (EUR)
extra|Dodatno|Extra|Extras|Suppléments|Tillägg|Papildus
extraEUR|Dodatni troškovi (EUR)|Extra costs (EUR)|Zusatzkosten (EUR)|Frais supplémentaires (EUR)|Extra kostnader (EUR)|Papildu izmaksas (EUR)
extraTT|Prtljag, izbor sjedišta, rezervacija|Luggage, seat choice, booking fee|Gepäck, Sitzplatz, Buchungsgebühr|Bagages, choix du siège, frais de réservation|Bagage, platsval, bokningsavgift|Bagāža, sēdvieta, rezervācijas maksa
total|Ukupno|Total|Gesamt|Total|Totalt|Kopā
stay|Smještaj|Stay|Unterkunft|Hébergement|Boende|Naktsmītne
stayName|Naziv smještaja|Name of stay|Name der Unterkunft|Nom de l'hébergement|Boendets namn|Naktsmītnes nosaukums
staysInfo|Napredni unos: više alternativa za isti grad. Kad postoje, zamjenjuju okvirnu cijenu noćenja.|Advanced: several alternatives for the same city. When present, they replace the approximate price per night.|Erweitert: mehrere Alternativen pro Stadt. Sie ersetzen den ungefähren Preis pro Nacht.|Avancé : plusieurs choix pour une même ville. Ils remplacent le prix approximatif par nuit.|Avancerat: flera alternativ för samma stad. De ersätter det ungefärliga priset per natt.|Papildu ievade: vairākas izvēles vienai pilsētai. Tās aizstāj aptuveno nakts cenu.
stayEstimate|Smještaj (okvirna cijena)|Stay (approximate price)|Unterkunft (ungefährer Preis)|Hébergement (prix approximatif)|Boende (ungefärligt pris)|Naktsmītne (aptuvena cena)
stayUnknown|Smještaj nije unesen|No stay entered|Keine Unterkunft eingetragen|Hébergement non saisi|Boende saknas|Naktsmītne nav ievadīta
stayUnknownInfo|Ukupna cijena ne sadrži noćenje|The total does not include lodging|Gesamtpreis ohne Übernachtung|Le total ne comprend pas l'hébergement|Totalpriset saknar övernattning|Kopsumma neietver naktsmītni
anyStay|Bilo koji smještaj|Any stay|Jede Unterkunft|Tout hébergement|Valfritt boende|Jebkura naktsmītne
station|Stanica|Station|Haltestelle|Gare|Station|Stacija
anyStation|Bilo koja stanica|Any station|Jede Haltestelle|Toute gare|Valfri station|Jebkura stacija
stationTT|Aerodrom ili stanica kao u unosu prevoza. Prazno znači da vrijedi za svaku.|Airport or station as entered under Transport. Leave empty for any.|Flughafen oder Bahnhof wie unter Anreise. Leer gilt für alle.|Aéroport ou gare comme dans Transport. Vide : valable pour toutes.|Flygplats eller station som under Transport. Tomt gäller alla.|Lidosta vai stacija kā sadaļā Transports. Tukšs lauks der visām.
line|Linija|Line|Linie|Ligne|Linje|Līnija
lineTT|Npr. 559 ili 559 + U7. Znak + dodaje još jedno prevozno sredstvo.|E.g. 559 or 559 + U7. Each + adds one more vehicle.|Z. B. 559 oder 559 + U7. Jedes + zählt als weiteres Verkehrsmittel.|P. ex. 559 ou 559 + U7. Chaque + ajoute un véhicule.|T.ex. 559 eller 559 + U7. Varje + lägger till ett fordon.|Piem., 559 vai 559 + U7. Katrs + pievieno vēl vienu transportlīdzekli.
useFor|Vrijedi za|Valid for|Gilt für|Valable pour|Gäller för|Der
useBoth|Oba smjera|Both ways|Beide Richtungen|Les deux sens|Båda hållen|Abiem virzieniem
useArrival|Dolazak|Arrival|Ankunft|Arrivée|Ankomst|Ierašanās
useDeparture|Odlazak|Departure|Abreise|Départ|Avresa|Izbraukšana
price|Cijena|Price|Preis|Prix|Pris|Cena
priceEUR|Cijena (EUR)|Price (EUR)|Preis (EUR)|Prix (EUR)|Pris (EUR)|Cena (EUR)
travel|Vožnja|Travel|Fahrzeit|Trajet|Restid|Brauciens
travelMin|Vožnja (min)|Travel (min)|Fahrzeit (Min.)|Trajet (min)|Restid (min)|Brauciens (min)
waiting|Čekanje|Waiting|Wartezeit|Attente|Väntetid|Gaidīšana
waitInline|čekanje|waiting|Wartezeit|attente|väntetid|gaidīšana
waitMin|Ukupno čekanje (min)|Total waiting (min)|Wartezeit gesamt (Min.)|Attente totale (min)|Total väntetid (min)|Kopējā gaidīšana (min)
colWaiting|Čekanje (min)|Waiting (min)|Wartezeit (Min.)|Attente (min)|Väntetid (min)|Gaidīšana (min)
colVehicles|Broj prevoznih sredstava|Number of vehicles|Anzahl der Verkehrsmittel|Nombre de véhicules|Antal fordon|Transportlīdzekļu skaits
sortFirst|Sortiraj prvo po|Sort first by|Zuerst sortieren nach|Trier d'abord par|Sortera först efter|Vispirms kārtot pēc
sortSecond|zatim po|then by|dann nach|puis par|sedan efter|pēc tam pēc
allCities|Svi gradovi|All cities|Alle Städte|Toutes les villes|Alla städer|Visas pilsētas
earliest|Najraniji polazak|Earliest departure|Früheste Hinreise|Départ au plus tôt|Tidigaste utresa|Agrākā izbraukšana
latest|Najkasniji povratak|Latest return|Späteste Rückreise|Retour au plus tard|Senaste hemresa|Vēlākā atgriešanās
minNights|Najmanje noćenja|Minimum nights|Nächte mindestens|Nuits minimum|Minst antal nätter|Minimums naktis
maxNights|Najviše noćenja|Maximum nights|Nächte höchstens|Nuits maximum|Högst antal nätter|Maksimums naktis
maxCost|Budžet (EUR)|Budget (EUR)|Budget (EUR)|Budget (EUR)|Budget (EUR)|Budžets (EUR)
maxCostTT|Najveći ukupni trošak. 0 znači bez ograničenja.|Highest total cost. 0 means no limit.|Höchste Gesamtkosten. 0 bedeutet ohne Grenze.|Coût total maximal. 0 : sans limite.|Högsta totalkostnad. 0 betyder ingen gräns.|Lielākās kopējās izmaksas. 0 nozīmē bez ierobežojuma.
sortBy|Poredaj po|Order by|Ordnen nach|Classer par|Ordna efter|Sakārtot pēc
transferBy|Lokalni prevoz biraj po|Choose local transfer by|Nahverkehr wählen nach|Choisir le transfert par|Välj lokal transfer efter|Vietējo transportu izvēlēties pēc
useDates|Ograniči datume|Limit dates|Datum begrenzen|Limiter les dates|Begränsa datum|Ierobežot datumus
allStays|Svi smještaji|All stays|Alle Unterkünfte|Tous les logements|Alla boenden|Visas naktsmītnes
useTransfers|Uračunaj lokalni prevoz|Include local transfers|Mit Nahverkehr|Avec transferts locaux|Med lokal transfer|Ar vietējo transportu
onlyFavorites|Samo omiljena|Favourites only|Nur Favoriten|Favoris seuls|Endast favoriter|Tikai izlase
btnSearch|Pretraži|Search|Suchen|Rechercher|Sök|Meklēt
btnSearchTT|Primjenjuje filtere na sve kombinacije|Applies the filters to all combinations|Wendet die Filter auf alle Kombinationen an|Applique les filtres à toutes les combinaisons|Tillämpar filtren på alla kombinationer|Lieto filtrus visām kombinācijām
btnFavorite|Dodaj u omiljena|Add to favourites|Zu Favoriten|Ajouter aux favoris|Lägg till i favoriter|Pievienot izlasei
btnUnfavorite|Ukloni iz omiljenih|Remove favourite|Favorit entfernen|Retirer des favoris|Ta bort favorit|Noņemt no izlases
btnFavoriteTT|Omiljena putovanja se čuvaju u planu|Favourite trips are kept in the plan|Favoriten werden im Plan gespeichert|Les favoris sont conservés dans le plan|Favoriter sparas i planen|Izlase tiek glabāta plānā
btnMap|Prikaži na karti|Show on map|Auf der Karte zeigen|Voir sur la carte|Visa på kartan|Rādīt kartē
btnMapTT|Prikazuje rutu izabranog putovanja|Shows the route of the selected trip|Zeigt die Route der gewählten Reise|Affiche l'itinéraire du voyage choisi|Visar rutten för den valda resan|Rāda izvēlētā ceļojuma maršrutu
btnPDF|PDF izvještaj|PDF report|PDF-Bericht|Rapport PDF|PDF-rapport|PDF pārskats
btnPDFTT|Snima karticu izabranog putovanja kao PDF|Saves the card of the selected trip as PDF|Speichert die Karte der gewählten Reise als PDF|Enregistre la fiche du voyage choisi en PDF|Sparar kortet för den valda resan som PDF|Saglabā izvēlētā ceļojuma kartīti PDF formātā
sortCost|Najniža cijena|Lowest price|Niedrigster Preis|Prix le plus bas|Lägsta pris|Zemākā cena
sortLongest|Najduži boravak|Longest stay|Längster Aufenthalt|Séjour le plus long|Längsta vistelsen|Ilgākā uzturēšanās
sortShortest|Najkraći boravak|Shortest stay|Kürzester Aufenthalt|Séjour le plus court|Kortaste vistelsen|Īsākā uzturēšanās
sortWaiting|Najmanje čekanja|Least waiting|Kürzeste Wartezeit|Moins d'attente|Minst väntetid|Mazākā gaidīšana
sortVehicles|Najmanje vozila|Fewest vehicles|Wenigste Umstiege|Moins de véhicules|Minst antal fordon|Mazāk pārsēšanos
nights|Noćenja|Nights|Nächte|Nuits|Nätter|Naktis
foundTrips|Broj prijedloga:|Suggestions found:|Gefundene Vorschläge:|Propositions trouvées :|Antal förslag:|Atrasti piedāvājumi:
noTrips|Nema putovanja za ove filtere. Provjeri datume, broj noćenja i da li grad ima i polazak i povratak.|No trips match these filters. Check the dates, the number of nights and that the city has both an outbound and a return option.|Keine Reise passt zu diesen Filtern. Bitte Datum, Nächte und Hin- und Rückfahrt der Stadt prüfen.|Aucun voyage ne correspond. Vérifiez les dates, le nombre de nuits et que la ville a un aller et un retour.|Inga resor matchar filtren. Kontrollera datum, antal nätter och att staden har både ut- och hemresa.|Filtriem neatbilst neviens ceļojums. Pārbaudi datumus, nakšu skaitu un vai pilsētai ir abi virzieni.
noFavorites|Nema omiljenih putovanja za ove filtere.|No favourite trips match these filters.|Keine Favoriten passen zu diesen Filtern.|Aucun favori ne correspond à ces filtres.|Inga favoriter matchar filtren.|Filtriem neatbilst neviens izlases ceļojums.
tripCard|Kartica putovanja|Trip card|Reisekarte|Fiche de voyage|Resekort|Ceļojuma kartīte
noTripSelected|Izaberi prijedlog putovanja u tabeli.|Select a trip suggestion in the table.|Einen Reisevorschlag in der Tabelle wählen.|Choisissez une proposition dans le tableau.|Välj ett reseförslag i tabellen.|Izvēlies ceļojuma piedāvājumu tabulā.
costBreakdown|Struktura troška|Cost breakdown|Kostenaufteilung|Répartition des coûts|Kostnadsfördelning|Izmaksu sadalījums
costTickets|Karte|Tickets|Tickets|Billets|Biljetter|Biļetes
costExtras|Dodatni troškovi|Extra costs|Zusatzkosten|Suppléments|Extra kostnader|Papildu izmaksas
costLodging|Smještaj|Lodging|Unterkunft|Hébergement|Boende|Naktsmītne
costTransfers|Lokalni prevoz|Local transfers|Nahverkehr|Transferts|Lokal transfer|Transfēri
colOutbound|Datum polaska|Outbound date|Datum Hinfahrt|Date aller|Datum utresa|Izbraukšanas datums
colReturn|Datum povratka|Return date|Datum Rückfahrt|Date retour|Datum hemresa|Atgriešanās datums
mapTrips|Prijedlozi putovanja|Trip suggestions|Reisevorschläge|Propositions de voyage|Reseförslag|Ceļojumu piedāvājumi
mapMissing|Nije u katalogu:|Not in the catalogue:|Nicht im Katalog:|Absent du catalogue :|Finns inte i katalogen:|Nav katalogā:
mapAll|Cijela Evropa|All of Europe|Ganz Europa|Toute l'Europe|Hela Europa|Visa Eiropa
mapTrip|Izabrano putovanje|Selected trip|Gewählte Reise|Voyage choisi|Vald resa|Izvēlētais ceļojums
mapAnimate|Pokreni animaciju|Play animation|Animation starten|Lancer l'animation|Spela animation|Palaist animāciju
mapAnimateTT|Prikazuje putovanje korak po korak|Shows the trip step by step|Zeigt die Reise Schritt für Schritt|Montre le voyage étape par étape|Visar resan steg för steg|Rāda ceļojumu soli pa solim
zoomIn|Približi|Zoom in|Vergrößern|Zoom avant|Zooma in|Tuvināt
zoomOut|Udalji|Zoom out|Verkleinern|Zoom arrière|Zooma ut|Tālināt
previousMonth|Prethodni mjesec|Previous month|Voriger Monat|Mois précédent|Föregående månad|Iepriekšējais mēnesis
nextMonth|Sljedeći mjesec|Next month|Nächster Monat|Mois suivant|Nästa månad|Nākamais mēnesis
today|Danas|Today|Heute|Aujourd'hui|I dag|Šodien
selectedTrip|Izabrano putovanje|Selected trip|Gewählte Reise|Voyage choisi|Vald resa|Izvēlētais ceļojums
noTransports|nema unesenog prevoza|no transport entered|keine Verbindung eingetragen|aucun transport saisi|ingen transport angiven|transports nav ievadīts
month1|Januar|January|Januar|Janvier|Januari|Janvāris
month2|Februar|February|Februar|Février|Februari|Februāris
month3|Mart|March|März|Mars|Mars|Marts
month4|April|April|April|Avril|April|Aprīlis
month5|Maj|May|Mai|Mai|Maj|Maijs
month6|Juni|June|Juni|Juin|Juni|Jūnijs
month7|Juli|July|Juli|Juillet|Juli|Jūlijs
month8|August|August|August|Août|Augusti|Augusts
month9|Septembar|September|September|Septembre|September|Septembris
month10|Oktobar|October|Oktober|Octobre|Oktober|Oktobris
month11|Novembar|November|November|Novembre|November|Novembris
month12|Decembar|December|Dezember|Décembre|December|Decembris
weekday1|pon|Mon|Mo|lun|mån|P
weekday2|uto|Tue|Di|mar|tis|O
weekday3|sri|Wed|Mi|mer|ons|T
weekday4|čet|Thu|Do|jeu|tor|C
weekday5|pet|Fri|Fr|ven|fre|Pk
weekday6|sub|Sat|Sa|sam|lör|S
weekday7|ned|Sun|So|dim|sön|Sv
"""
root = os.path.join(os.path.dirname(__file__), "..")
rows = [l.split("|") for l in TABLE.strip().splitlines()]
bad = [r[0] for r in rows if len(r) != len(LANGS) + 1 or not all(c.strip() for c in r)]
keys = [r[0] for r in rows]
bad += sorted({k for k in keys if keys.count(k) > 1})
if bad: sys.exit(f"Neispravni redovi: {bad}")
for i, lang in enumerate(LANGS, 1):
    with open(os.path.join(root, "res", "tr", f"main_{lang}.xml"), "w", encoding="utf-8", newline="\n") as f:
        f.write('<?xml version="1.0" encoding="UTF-8"?>\n<DevRes>\n\t<Translations>\n')
        for r in rows:
            # natID parser cuva pravi novi red u atributu, kao u DevRes.xml primjera
            text = escape(r[i], {'"': "&quot;", "\\n": "\n"})
            f.write(f'\t\t<Res id="{r[0]}" tr="{text}"/>\n')
        f.write("\t</Translations>\n</DevRes>\n")
# Svaki kljuc iz koda mora postojati u tabeli
used = set()
for name in os.listdir(os.path.join(root, "src")):
    code = open(os.path.join(root, "src", name), encoding="utf-8").read()
    used |= set(re.findall(r'\btr\("([^"]+)"\)', code))
    for cond in re.findall(r'\btr\([^"()]*\?[^;]*?\)', code): used |= set(re.findall(r'"([^"]+)"', cond))
missing = used - set(keys) - {"Ok", "Cancel"}
print("tekstova:", len(keys), "jezika:", len(LANGS), "nedostaje:", sorted(missing))
literals = "".join(open(os.path.join(root, "src", n), encoding="utf-8").read() for n in os.listdir(os.path.join(root, "src")))
print("neiskoristeni:", [k for k in keys if f'"{k}"' not in literals and not re.match(r"(month|weekday)\d+", k)])
