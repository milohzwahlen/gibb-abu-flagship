# Flugtag-Anleitung – Testflüge des Flagship

> Diese Anleitung ist bewusst **deutsch** (Ausnahme zur Repo-Regel «alles Englisch»):
> sie wird auf dem Feld gelesen. Die englische Kurzfassung mit allen Details ist die
> Checkliste **P1** in `bench-tests.md`.

Termin: **Samstag, 5. Dezember 2026** (bei schönem Wetter). Danach: Auswertung,
Druckauftrag am 6. Dezember, Abgabe inkl. Video am 10. Dezember um 10:30.

## 1. Am Vorabend

1. **Flagship flashen** (Akku zuerst, dann USB), im Ordner `firmware`:
   ```
   pio run -e flight -t upload
   ```
   Die Bodenstation ist schon aktuell.
2. **Laden:** Flugakku (nur im LiPo-Bag) und Laptop.
3. **Wiegen** – ganzes Flugzeug mit Akku. Gewicht notieren (finales Abfluggewicht für
   die Doku, beim Bau waren es 261 g). Versicherung und SMV Code of good practice sind
   erledigt (ADR-017) – Versicherungsbestätigung mitnehmen.
4. **Schwerpunkt:** Flugzeug auf zwei Fingern ausbalancieren, ca. **4–5 cm hinter der
   Flügelvorderkante**. Lieber etwas kopflastig als schwanzlastig.
5. **Trim prüfen:** Rumpf waagrecht hinstellen, USB, `pio device monitor` →
   `roll` und `pitch` ungefähr 0. Mehr als ±2° → Werte an Claude Code, Trim anpassen.
6. **Laptop:** Ruhezustand, Bildschirmsperre und USB-Energiesparen **aus**. Die
   Bodenstation bekommt ihren Strom vom Laptop: Laptop schläft = keine Steuerung =
   Failsafe.
7. **Einpacken:** USB-Kabel fürs Flagship, Propeller + Ersatzpropeller, Klebeband,
   Werkzeug, Versicherungsbestätigung, Kamera / Handy für das Video.

## 2. Rollen

- **Pilot:** steuert, schaut nur auf das Flugzeug.
- **Co-Pilot am Laptop:** tippt die Markierungen, beobachtet die `T,`-Zeilen, schaut
  auf die Zeit (ca. 2 min pro Flug), organisiert das Video.

## 3. Auf dem Feld – einmal zu Beginn

1. **Wind schwach** (Blätter bewegen sich kaum). **Niemand im 50-m-Umkreis**
   (ADR-013), Sichtkontakt immer.
2. Bodenstation an den Laptop, dann:
   ```
   cd ~/Development/gibb-abu-flagship/firmware
   pio device monitor -f log2file
   ```
   Das Fenster **bleibt den ganzen Tag offen** – nicht schliessen.
3. Flagship-Akku einstecken, Flugzeug **2 s ruhig liegen lassen** (Gyro-Kalibrierung).
4. Ein paar Minuten warten, bis das GPS Satelliten hat: in den `T,`-Zeilen ist die
   **drittletzte Zahl** (`gps_fix`) auf **1**. Ohne Fix kann man trotzdem fliegen – es
   fehlen dann nur Geschwindigkeit und Distanz.

## 4. Vor jedem Flug

1. Co-Pilot tippt eine **Markierung** in den Monitor + Enter, z. B.
   `flight 1 stab off` (max. 31 Zeichen, keine Kommas). Das Auswertungs-Tool benennt
   den Flug danach.
2. In den `T,`-Zeilen prüfen: `imu_ok` = 1, `baro_ok` = 1, `failsafe` = 0
   (die letzten Zahlen der Zeile: `…,failsafe,imu_ok,baro_ok,gps_fix,stab_active`).
3. **Ruder prüfen** (Stabilisierung AUS, von **hinten** gesehen):
   - Knüppel zu dir → Höhenruder-Hinterkante **hoch**
   - Knüppel rechts → Seitenruder-Hinterkante **nach rechts**
4. **Stabilisierung prüfen** (Knopf Joystick 1 → EIN), Flugzeug kippen:
   - Nase runter → Höhenruder **hoch**
   - rechter Flügel runter → Seitenruder **nach links**

   Danach Stabilisierung so einstellen, wie es der Flugplan für diesen Flug sagt.
5. Propeller dran. **Scharfschalten** (Knopf Joystick 2), kurz Gas geben, wieder auf 0.
6. **Gegen den Wind** mit mittlerem Gas werfen, Flügel waagrecht.
7. Ca. **2 Minuten fliegen, innerhalb 50 m**. Dabei **Hands-off-Phasen**: in sicherer
   Höhe, im Geradeausflug, beide Steuerknüppel 5–10 s loslassen. Ohne Stabilisierung
   kürzer und sofort übernehmen, wenn es kippt. Diese Phasen sind der faire Vergleich
   mit / ohne Stabilisierung (die eigenen Steuerbewegungen zählen dann nicht mit).
8. Landen, **sofort entschärfen** (das Tool zählt bis zum Entschärfen), Akku raus.

## 5. Flugplan

| Flug | Stabilisierung | Ziel |
|---|---|---|
| 1 | AUS | Trimmen: fliegt es geradeaus mit Knüppeln in der Mitte? Gefühl für die Steuerung. |
| 2 | AUS | Daten ohne Stabilisierung: Geraden, Kurven, Hands-off-Phasen. |
| 3 | AUS beim Start, **EIN in sicherer Höhe** (> 15 m) | Erster Test der Regler. Wackelt es, dreht es weg oder taucht es ab → **sofort Knopf drücken** (AUS) und von Hand fliegen. |
| 4 | EIN | Daten mit Stabilisierung, gleiches Programm wie Flug 2. |
| 5 | EIN (AUS, falls 3/4 schlecht waren) | Zweiter Datensatz. |

Markierungen z. B.: `flight 1 stab off`, `flight 3 stab on at height`,
`flight 4 stab on`. Besonderes (Böe, harte Landung, Kp geändert) ebenfalls als
Markierung tippen.

## 6. Wenn etwas schiefgeht

| Problem | Was tun |
|---|---|
| Stabilisierung schaukelt das Flugzeug auf | Knopf Joystick 1 (AUS), von Hand fliegen. Nach der Landung in `firmware/src/flight/config.h` beim betroffenen Regler `kp` um ca. 30 % senken (Nicken: `kPitchGains`, Rollen: `kRollGains`), flashen (Akku, dann USB), Markierung z. B. `flight 4 pitch kp 14`. |
| Stabilisierung reagiert zu träge | `kp` um 30 % erhöhen. Immer nur einen Wert auf einmal ändern. |
| Bodenstation zeigt `LOST` | Meist fehlt nur die Telemetrie, gesteuert wird trotzdem (Reichweitentest). Näher fliegen. |
| Verbindung ganz weg | Nach 0.5 s Failsafe: Motor aus, Ruder neutral, das Flugzeug gleitet runter. |
| Notfall | Knopf Joystick 2 = entschärfen = Motor sofort aus. |
| Flugzeug beschädigt | Nicht mehr fliegen. Fotos fürs Video / die Doku machen. |

## 7. Nach den Flügen

1. Im Monitor **Ctrl+C**.
2. Log kopieren (genauer Name mit `ls firmware/logs`), im Hauptordner des Repos:
   ```
   cd ~/Development/gibb-abu-flagship
   cp firmware/logs/device-monitor-XXXXXX-XXXXXX.log data/flights/2026-12-05-flights.log
   ```
   Wurde der Monitor zwischendurch neu gestartet, gibt es mehrere Dateien – alle
   kopieren und dem Tool in zeitlicher Reihenfolge übergeben.
3. **Auswertung:**
   ```
   python3 tools/flight_analysis.py data/flights/2026-12-05-flights.log
   ```
   Alle Flugtage zusammen (alle `data/flights/*.log`, Reihenfolge nach Datum im
   Dateinamen):
   ```
   python3 tools/flight_analysis_all.py
   ```
   Ergebnis: `data/flights/gesamtauswertung/index.html`. Nach Commit und Push auf
   `main` erscheint die Gesamtauswertung automatisch online (GitHub Pages):
   https://milohzwahlen.github.io/gibb-abu-flagship/
4. Im Browser öffnen: `data/flights/2026-12-05-flights/index.html`.
   Flugzeit und Tabellen zählen nur die Zeit in der Luft (Wurf bis das Flugzeug ruhig
   liegt); die Grafiken zeigen Wurf und Landung / Aufprall als gestrichelte Linien.
   - `report.md`: Tabellen für die Doku (deutsch)
   - `*.svg`: Grafiken, direkt in Word / LibreOffice einfügen
   - `flight-<n>.csv`: Daten pro Flug, `summary.csv`: Übersicht für Excel
5. Noch auf dem Feld: Flug mit 0 % GPS-Fix oder viel Telemetrie-Verlust? Dann wenn
   möglich wiederholen.
6. Tabelle aus der Ausgabe an Claude Code schicken → Ergebnisse in die Doku eintragen,
   Erkenntnisse für die VA formulieren.

## 8. Was die Auswertung misst

| Grösse | Bedeutung |
|---|---|
| Flugzeit | Vom Start (Gas mind. 5 s über 0) bis zum Entschärfen |
| Max. Höhe | Barometer, relativ zum Ort beim Scharfschalten |
| Geschwindigkeit, Distanz, GPS-Strecke | GPS (nur mit Fix) |
| Telemetrie-Verlust, längste Lücke | Wie viele der 10 Telemetrie-Pakete pro Sekunde am Boden ankamen |
| Steuerpaket-Verlust | Wie viele der 50 Steuerpakete pro Sekunde im Flugzeug fehlten |
| RSSI | Signalstärke beim Flugzeug (dBm, näher bei 0 = stärker) |
| Std.-Abw. Roll / Nick | Wie stark die Fluglage schwankt – tiefer = ruhiger |
| Rollrate / Nickrate RMS | Wie schnell sich das Flugzeug typischerweise dreht – tiefer = ruhiger |
| «Knüppel in der Mitte» | Nur Momente ohne Steuereingabe → fairer Vergleich mit / ohne Stabilisierung |
