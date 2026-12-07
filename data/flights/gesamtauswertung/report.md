# Flugauswertung

Quelle: `2026-12-05-flights.log`, `2026-12-06-flights.log`, `2026-12-07-flights-1.log`, `2026-12-07-flights-2.log`

Erstellt mit `tools/flight_analysis.py`. Flug = scharfgeschaltete Phase von mindestens 10 s. Die Zahlen zählen nur die Zeit **in der Luft**: vom Wurf (erste Drehung schneller als 45 °/s) bis das Flugzeug ruhig liegt (alle Drehraten unter 8 °/s während 1.5 s). Die Grafiken zeigen den ganzen Flug vom Gasgeben bis zum Entschärfen, Wurf und Landung / Aufprall sind gestrichelt markiert.

## Flüge

| # | Flug | Log | Flugzeit (s) | Max. Höhe (m) | Max. Geschw. (m/s) | Max. Distanz (m) | GPS-Strecke (m) | GPS-Fix % | Stabilisierung % |
|---|---|---|---|---|---|---|---|---|---|
| 1 | flight 1 stab off | 2026-12-05-flights | 1.8 | 0.4 | 8.3 | 6.6 | 7 | 100 | 0 |
| 2 | flight 2 stab off | 2026-12-06-flights | 3.3 | 2.3 | 6.9 | 3.9 | 8 | 100 | 0 |
| 3 | flight 3 stab off | 2026-12-06-flights | 2.4 | 4.0 | 5.8 | 6.3 | 8 | 100 | 0 |
| 4 | flight 4 stab off | 2026-12-07-flights-1 | 10.9 | 3.1 | 8.2 | 25.4 | 52 | 100 | 0 |
| 5 | flight 5 stab on | 2026-12-07-flights-2 | 1.4 | 0.4 | 7.9 | 6.7 | 7 | 100 | 100 |

## Funk im Flug

| # | Flug | Telemetrie-Verlust % | Längste Lücke (s) | Steuerpaket-Verlust % | RSSI min. (dBm) | RSSI Mittel (dBm) |
|---|---|---|---|---|---|---|
| 1 | flight 1 stab off | 0.0 | 0.1 | 0.0 | -66 | -46 |
| 2 | flight 2 stab off | 0.0 | 0.1 | 0.4 | -61 | -46 |
| 3 | flight 3 stab off | 0.0 | 0.1 | 0.0 | -63 | -54 |
| 4 | flight 4 stab off | 0.0 | 0.1 | 0.2 | -77 | -61 |
| 5 | flight 5 stab on | 0.0 | 0.1 | 0.0 | -72 | -54 |

## Stabilität mit und ohne Stabilisierung (alle Flüge)

| Daten | Sekunden | Rollwinkel Std.-Abw. (°) | Nickwinkel Std.-Abw. (°) | Rollrate RMS (°/s) | Nickrate RMS (°/s) |
|---|---|---|---|---|---|
| Stabilisierung AUS – alle | 19 | 52.7 | 37.6 | 58.9 | 114.6 |
| Stabilisierung EIN – alle | 2 | 5.9 | 8.9 | 73.4 | 62.7 |
| Stabilisierung AUS – Knüppel in der Mitte | 10 | 34.4 | 34.0 | 64.0 | 82.8 |
| Stabilisierung EIN – Knüppel in der Mitte | 0 | 4.0 | 12.3 | 37.3 | 90.2 |

Std.-Abw. = Standardabweichung: wie stark der Winkel um seinen Mittelwert schwankt. RMS = typische Grösse der Drehrate. Tiefer = ruhigerer Flug. «Knüppel in der Mitte» verwendet nur Momente ohne Steuereingabe des Piloten (|Knüppel| < 50 von 1000) – das ist der faire Vergleich.

![](stability-comparison.svg)

## Flug 1: flight 1 stab off

![](flight-1-attitude.svg)
![](flight-1-rates.svg)
![](flight-1-elevator.svg)
![](flight-1-rudder.svg)
![](flight-1-altitude.svg)
![](flight-1-speed.svg)
![](flight-1-distance.svg)
![](flight-1-rssi.svg)
![](flight-1-packet-loss.svg)
![](flight-1-throttle.svg)
![](flight-1-track.svg)

## Flug 2: flight 2 stab off

![](flight-2-attitude.svg)
![](flight-2-rates.svg)
![](flight-2-elevator.svg)
![](flight-2-rudder.svg)
![](flight-2-altitude.svg)
![](flight-2-speed.svg)
![](flight-2-distance.svg)
![](flight-2-rssi.svg)
![](flight-2-packet-loss.svg)
![](flight-2-throttle.svg)
![](flight-2-track.svg)

## Flug 3: flight 3 stab off

![](flight-3-attitude.svg)
![](flight-3-rates.svg)
![](flight-3-elevator.svg)
![](flight-3-rudder.svg)
![](flight-3-altitude.svg)
![](flight-3-speed.svg)
![](flight-3-distance.svg)
![](flight-3-rssi.svg)
![](flight-3-packet-loss.svg)
![](flight-3-throttle.svg)
![](flight-3-track.svg)

## Flug 4: flight 4 stab off

![](flight-4-attitude.svg)
![](flight-4-rates.svg)
![](flight-4-elevator.svg)
![](flight-4-rudder.svg)
![](flight-4-altitude.svg)
![](flight-4-speed.svg)
![](flight-4-distance.svg)
![](flight-4-rssi.svg)
![](flight-4-packet-loss.svg)
![](flight-4-throttle.svg)
![](flight-4-track.svg)

## Flug 5: flight 5 stab on

![](flight-5-attitude.svg)
![](flight-5-rates.svg)
![](flight-5-elevator.svg)
![](flight-5-rudder.svg)
![](flight-5-altitude.svg)
![](flight-5-speed.svg)
![](flight-5-distance.svg)
![](flight-5-rssi.svg)
![](flight-5-packet-loss.svg)
![](flight-5-throttle.svg)
![](flight-5-track.svg)
