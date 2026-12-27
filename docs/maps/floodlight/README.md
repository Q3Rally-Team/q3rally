# Floodlight Speedway

Speedway unter Flutlicht, die drei Karten in einer ist: 4-Team-CTF auf dem Oval,
dazu Racing, Team Racing, Racing DM, Team Racing DM und Elimination auf drei
Streckenlängen, alle auch rückwärts. Nachfolger der Blockout-Box „Flag Frenzy
Speedway" (`q3r_ctf4_01`). Erzeugt von `tools/maptools/make_floodlight.py`
(Python 3 + Pillow, nutzt `tools/maptools/q3r_mapgen`).

**Stand: Stufe 3c (Levelshot, Intro, Rotationen).** Geometrie und alle Entities,
Flutlicht und Nachthimmel, Tribünen, Fangzaun, Startportal, Boxengebäude, Fahrerlager,
Brücke, Parkplatz, Tankstelle, Waldgürtel, Leitplanken, Texturen, Fahrbahnmarkierungen,
Anzeigeturm mit Live-Score, LED-Werbebanden und Bodenbeschriftung, Levelshot,
Intro-Kamerafahrten, die Server-Rotationen und Regen.

![Übersicht](floodlight_layout.png)

## Anlage

- **Oval:** abgerundetes Quadrat, Geraden 4.800 Units, Kurvenradius 1.400 (Mittellinie),
  Fahrbahn 1.024 breit, auf einem Damm 256 über dem Gelände. Vier Steilkurven mit
  16 Grad; die Überhöhung baut sich von 400 Units vor der Kurve bis 900 Units in die
  Kurve weich auf. Die Fahrbahn besteht aus Dreiecks-Prismen (auf dem Oval sechs
  Streifen quer, sonst zwei), deren Ecken die Nachbarn exakt teilen: keine Stufen,
  auch wo sich die Querneigung ändert. Außen eine Mauer mit Clip
  darüber, innen eine niedrige Mauer zum Infield.
- **Basen** außen an den Kurven (Blau NO, Rot NW, Grün SW, Gelb SO): Hof auf
  Streckenhöhe mit L-Halle, Flagge unter einem Dach in Teamfarbe. Je eine Boxengasse
  auf beide benachbarten Geraden (kurz vor der Kurve) und ein Tunnel unter der
  eigenen Kurve ins Infield (216 Units lichte Höhe).
- **Infield:** die Kranhalle aus dem alten Blockout, größer (1.792 im Quadrat), Tore
  zu allen vier Seiten, Brückenkran, Container als Deckung. Von der Mitte jeder Geraden
  führt eine Rampe ins Infield.
- **Außenring:** auf Geländehöhe um die ganze Anlage, Fahrbahn 768 breit, Leitplanken
  auf beiden Seiten. Ausfahrt von der Ostgeraden, Schikane im Nordosten (Fahrerlager),
  Wechselkurven im Westen (Parkplatz), Bogen im Südwesten (Servicebereich), Einfädeln
  auf die Südgerade. Im Norden zweigt die Verbindung der mittleren Länge ab und
  kommt auf der Nordgeraden zurück.

## Streckenlängen

Start/Ziel auf der Südgeraden (x = 900), gefahren gegen den Uhrzeigersinn.

| Länge | `g_trackLength` | Route | Runde | Checkpoints |
|---|---|---|---|---|
| Kurz | 0 | das Oval | 27.996 Units | 13 |
| Mittel | 1 | Ostgerade → Außenring Nordost → Verbindung → Nordgerade → Oval | 41.904 Units | 22 |
| Lang | 2 | Ostgerade → ganzer Außenring → Südgerade | 59.992 Units | 30 |

Rundenzeiten im Spiel gefahren: kurz 25,85 s, mittel 40,10 s, lang 53,05 s (Arena
`laptime "0:26 / 0:40 / 0:53"`). Bots und FPS sind im Spiel abgenommen. Checkpoints 1–3 (vor Kurve 1, in
Kurve 1, vor der Ausfahrt) teilen sich alle Längen; danach hat jede Länge ihre
eigenen (`onlyTrackLength`). Einer vor jeder Kurve, auf langen Abschnitten weitere,
mindestens 850 auseinander, alle still (spawnflag 4). Liste in `validation.json`.

`reversable 1`: alle drei Längen auch rückwärts. Die Startaufstellung (8 Plätze,
nummeriert) dreht das Spiel dafür selbst um.

**Bot-Routen und Intro:** `maps/q3r_floodlight_tl0.bpd`, `_tl1.bpd`, `_tl2.bpd` kommen aus
dem Generator. Die Bezier-Griffe sind in der Ebene an die Mittellinie angepasst (größte
Abweichung 60 / 62 / 97 Units) und in der Höhe an die Fahrbahn (33 / 44 / 29 Units;
vorher hatten die Griffe keine Höhe, und die Kurve lag in den Steilkurven bis zu 147
Units unter der Fahrbahn). Aus denselben Dateien baut das Spiel die Intro-Kamerafahrt
(23 s kurz, 30 s mittel und lang); geprüft für alle drei Längen in beiden Richtungen.

**Levelshot:** `levelshots/q3r_floodlight.jpg` (1280×720), Ultra-Einstellungen, aus
der Luft über der Südostkurve: Steilkurve, Startportal, Haupttribüne und der
Anzeigeturm in der Mitte.

**Rotationen:** Die Server-Configs (`tools/servercfg/build_server_configs.py`) nehmen
die Karte jetzt in allen Modi ihrer `type`-Zeile auf, also auch in Racing, Racing DM,
Team Racing, Team Racing DM, Elimination und Ghost Race samt den gemischten Rotationen.
Die Rotationen setzen `g_trackLength` nicht; es gilt die Länge des Servers.

## Modi und Längen über Keys

| Was | Keys | Wirkung |
|---|---|---|
| Sperren an Ausfahrt, Verbindung, Einfädeln | `gametype "ctf4"` | Außenring im CTF zu |
| Sperre Ausfahrt Ost | Racing-Modi, `onlyTrackLength "0"` | nur kurz zu |
| Sperre Verbindung an der Nordgeraden | Racing-Modi, `onlyTrackLength "02"` | nur mittel offen |
| Sperre Einfädeln Südgerade | Racing-Modi, `onlyTrackLength "01"` | nur lang offen |
| Quer über die Ostgerade (y = 700) | Racing-Modi, `onlyTrackLength "12"` | mittel und lang verlassen das Oval |
| Quer über die Nordgerade (x = 400) | Racing-Modi, `onlyTrackLength "1"` | mittel biegt nach Westen ab |
| Quer über die Südgerade (x = −1300) | Racing-Modi, `onlyTrackLength "2"` | lang biegt nach Osten ab |
| Ring an der Verbindung / quer über den Ring (x = 600) | `"2"` / `"1"` | trennt mittel und lang im Norden |
| Boxengassen, Infield-Rampen | Racing-Modi | Basen und Infield nur im CTF |
| Checkpoints, Start/Ziel, Startplätze | Racing-Modi | nicht im CTF |

Racing-Modi heißt `gametype "racing racing_dm team_racing team_racing_dm elimination"`.
Der Filter prüft mit `strstr`, ob der Name des laufenden Modus im Wert steht; Ghost Race
läuft als `racing` mit. Alle Sperren sind `func_static` (81 Brushes).

## Licht

![Lightmaps von oben](floodlight_lighting.png)

- **Nacht:** eigener Himmel `q3r_floodlight/sky` (Darkcity-Skybox, schwacher Mond,
  Dunst, Farbfilter `night`). `_ambient 6`, `_minlight 12`.
- **Oval:** 16 Flutlichtmasten (`floodmast.md3`, `modelscale 2`, rund 1.000 hoch), je vier
  außen an jeder Kurve, 2.280 vom Kurvenmittelpunkt. Die beiden mittleren strahlen auf
  die Kurve (Spot 40.000, Kegel 900), die äußeren die angrenzende Gerade hinunter
  (60.000, Kegel 1.400). Die Kurvenmitte (Tunnelrampe) bleibt frei.
- **Basen:** je zwei Masten in Teamfarbe (`floodmast_<team>.md3`, `modelscale 1.4`) an den
  freien Hofecken, auf die Flagge gerichtet (60.000, Kegel 1.300), Licht leicht getönt.
- **Infield:** vier Masten (`modelscale 1.2`) an den Hallenecken, auf die Rampen gerichtet.
- **Außenring und Verbindung:** Natriumdampf-Laternen (`streetlamp.md3`) hinter der Mauer,
  etwa alle 960 Units, Seiten abwechselnd, Licht 1.300. Zwischen den Inseln bleibt es
  dunkel. Je zwei Laternen an jeder Boxengasse. Auf erhöhter Fahrbahn (Boxengassen,
  Rampen, Brücke) steht die Laterne auf dem Fahrbahnblock hinter der Leitplanke, auf
  Fahrbahnhöhe; auf Geländehöhe hinter der Mauer im Gras. Steht an der Stelle eine andere
  Straße (Einmündungen), rückt sie bis zu 12 Samples weiter; die zwei Laternen an der
  Einmündung der Verbindung in den Ring entfallen (`lamps_skipped` in `validation.json`).
- **Tunnel und Halle:** Lampen wie in Stufe 1.
- **Lampenschatten:** `tools/maptools/inject_lights.py` schreibt die 137 Lichter (28 Spots)
  nach dem Licht-Durchgang zurück in die BSP. Die Spots der Masten haben
  `_q3r_shadowrange` (1,6-fache Entfernung zum Ziel, mindestens 3.000; jetzt 3.000 bis
  4.100 Units): Ohne den Key reicht ihr Schattenbild nach dem Lichtwert rund 17.600 Units
  weit, also über die ganze Map, und jede Schatten-Map zeichnete etwa 19.000 Flächen. Der
  Schatten blendet im letzten Viertel der Reichweite aus.
- Masten im Fahrbereich (Basen, Infield) bekommen einen unsichtbaren, festen Brush um den
  Schaft.

## Bauten

- **Haupttribüne** außen an der Start-/Zielgeraden (x 330 bis 1.300, mehr Platz lassen
  Einfädelspur und Boxengasse Gelb nicht): Sitzreihen als Keil mit Zuschauer-Textur,
  Rückwand, ein Dach auf Stützen, oben drauf der verglaste Race-Control-Raum. Vorne eine
  Reihe stehender Zuschauer (`peeprow`, nicht fest).
- **Gegentribüne** außen an der Westgeraden (y −1.250 bis 1.250), offen. Nord- und
  Ostgerade haben außen keinen Platz (Verbindung, Ausfahrt).
- **Infield-Tribünen:** vier kleine Tribünen innen an jeder Geraden, für alle Teams
  gleich (CTF: Deckung im Infield).
- **Fangzaun** auf der Außenmauer des Ovals, bis zur Clip-Fläche darüber; ohne eigene
  Kollision. Feines Maschengitter (32 Units pro Kachel), Pfähle etwa alle 256 Units und an
  jedem Zaunende, Oberholm.
- **Startportal** über Start/Ziel: Pfosten auf Innen- und Außenmauer, Balken mit
  Q3Rally-Startbanner, zwei Startampeln (`rally_startlight`, zum Feld gerichtet).
- **Boxengebäude der Basen:** die L-Halle mit Garagenfront zum Hof, Band in Teamfarbe
  und Vordach über den Toren (336 über dem Hof, Autos fahren darunter durch).
- Zwischenszene von der Haupttribüne aus.

## Texturen und Markierungen

- **Oval:** weiße Randlinien innen und außen, rot-weiße Curbs (Blöcke von 64 Units,
  immer quer zur Fahrtrichtung) an der Innenkante der vier Steilkurven, aufgemalte
  Startaufstellung (Frontbalken und Seitenstrich je Platz), breitere Schachbrett-Linie.
- **Ovalmauern:** helle Betonplatten mit Fugen zur Strecke (eigene Textur
  `textures/q3r_floodlight/wall.jpg`, vom Generator erzeugt), rotes Band entlang der Mauer.
- **Außenring, Verbindung, Boxengassen, Zufahrt:** weiße Randlinien.
- **Basen:** Hofmauern in Teamfarbe, weißer Rahmen um die Flaggenzone.
- **Infield:** Stadionrasen (`lawn01`), Betonwege von den Hallentoren zu den Rampen,
  Betonboden in der Halle. Die Kranhalle hat Wellblech, Dach und Stahl `tin`, der Kran ist gelb.
- **Gebäude:** Beton (`concrete02`) statt der Layout-Texturen; Gelände außen `grass07`.
- Alle Markierungen sind nicht-feste Brushes knapp über der Fahrbahn (`polygonOffset`);
  die AAS-Ersatzkarte lässt sie weg. Gezeichnet wird nur die sichtbare Seite (oben, beim
  roten Band an der Mauer die Seite zur Strecke), die übrigen Seiten sind `common/nodraw`.
  Vorher hatte jeder Streifen fünf Flächen; das waren rund 14.000 Flächen mehr, die jede
  Ansicht und jede Lampenschatten-Map sortieren musste.

## Leitplanken

Außenring, Verbindung, Boxengassen und Zufahrt haben statt Betonmauern Leitplanken:
eine W-Profil-Planke (Armco-Textur aus Figure 8) 12 bis 32 Units über der Fahrbahn an
der Kante, Pfosten etwa alle 128 Units und an jedem Ende. Dahinter steht die alte Mauer
weiter als unsichtbarer, fester Brush bis 128 Units über der Fahrbahn, damit niemand
über die Brückenkuppe hinausfliegt. Oval (Betonmauer mit Fangzaun), Tunnel und
Infield-Rampen behalten ihren Beton.

Planken, Pfosten, Zaunpfähle und der obere Zaunholm sind keine Brushes, sondern
Modellgeometrie (`DetailMesh` im Generator): OBJ-Dateien je 2.048er-Zelle in
`baseq3r/models/mapgen/q3r_floodlight/`, die q3map2 über `misc_model` in die BSP
übernimmt und pro Vertex beleuchtet. Alles mit einem Material in einer Zelle ist eine
Fläche: 205 statt rund 14.500. Die Dateien schreibt der Generator bei jedem Lauf neu;
sie sind nur Eingabe für q3map2 und stehen nicht im Repo (`.gitignore`, `.obj` wird auch
nicht ausgeliefert). Kollision brauchen sie nicht, sie stehen in der unsichtbaren Mauer
bzw. im Clip des Fangzauns.

## Anzeigeturm, Werbung, Bodenbeschriftung

- **Anzeigeturm:** die Stadion-Anzeigetafel der Autoball-Maps
  (`models/mapobjects/q3r_scoreboard`, Maßstab 3,2) auf vier Stahlbeinen über dem Dach
  der Kranhalle, Mitte auf z 1349, vier Bildschirme. `rally_scoreboard` mit `dist`,
  `width`, `height` im selben Maßstab, `range` 16.000. Was sie zeigt (cgame,
  `cg_autoball.c`): in CTF4 die vier Teamstände in Teamfarbe über der Uhr, in den
  Rennmodi die Runde des Führenden (`LAP 2/3`, `FINISH`, vor dem Start `READY`) über
  seiner Rennzeit, sonst wie bisher Rot : Blau und die Uhr. Die Glyphen-Textur hat dafür
  zehn Zeichen mehr (`PNERSTHD/Y`, `tools/mapobjects/make_scoreboard_glyphs.py`).
- **LED-Banden:** an der Außenmauer des Ovals auf allen vier Geraden, 360 x 90 zwischen
  Mauerfuß und rotem Band, nicht über Öffnungen (Boxengassen, Ring, Verbindung) und nicht
  am Startportal: 12 Stück. Die Logos sind die erfundenen Marken aus dem Paintshop
  (`gfx/paintshop/stickers/world_*.png`): Night City Motors, Gravel King, Desert Dragway,
  Nitro, Mesa Ridge Radio, Q3Rally, Canyon Cruise, Midnight Diner. Der Generator setzt sie
  auf eine dunkle LED-Fläche mit Zeilenraster (`textures/q3r_floodlight/ad_*.jpg`); der
  Shader leuchtet zur Lightmap etwas selbst.
- **Plakate über den Hallentoren:** 1120 x 280 über jedem der vier Tore der Kranhalle
  (Q3Rally, Night City, Gravel King, Mesa Ridge), zum Oval hin.
- **Bodenbeschriftung:** „PIT“ auf jeder Boxengasse kurz vor der Basis (lesbar beim
  Hineinfahren), der Teamname in Teamfarbe mit weißem Rand auf jedem Basis-Hof
  (Barlow Condensed Bold, Decals mit `alphaFunc` und Lightmap nur auf den Buchstaben).
- Alles davon fehlt in der AAS-Ersatzkarte (nicht fest bzw. außer Reichweite).

## Wetter

Worldspawn `weather "rain"`, `weatherChance "55"`: mit `g_weather 1` (wie die Karte
sagt) regnet es rund 55 % der Zeit; Schauer bauen sich auf, halten und ziehen ab
(`weatherCycle`, `weatherStrength` und `weatherWind` auf den Vorgaben 90–300 s, 0,4–1
und 30–250). `g_weather 0` hält die Karte trocken, Ghost Race ist immer trocken. Unter
Dächern (Hallen, Tribünen, Boxengebäude, Brücke) bleibt es trocken, das Raster dafür
baut der Server beim Laden (161 × 161 Zellen zu 128 Units).

## Umgebung

- **Brücke (Nord):** Der Außenring steigt bei x −2.600 mit einer Kuppe 288 Units an
  (Rampen je 1.800, oben 600 flach, höchstens etwa 24 Prozent) und überquert dort eine
  Zufahrtsstraße. Unter der Brücke 256 Units lichte Höhe, die Fahrbahn der Brücke liegt
  auf einer 32 Units dicken Platte. Die Zufahrt endet südlich an einem kleinen
  Streckenposten mit zwei Autos; sie ist nicht befahrbar (keine Verbindung).
- **Fahrerlager (Nordost, in der Schikane):** drei Renntransporter (40-Fuß-Auflieger aus
  Figure 8, `modelscale 1.5`, dazu Zugmaschine), rote Markisen, Autos, Reifenstapel und
  Reifenwände.
- **Parkplatz (West, hinter der Gegentribüne):** Asphalt mit Stellplatzlinien, 45
  abgestellte Autos in drei Reihen, drei Laternen.
- **Tankstelle (Südwest, im Bogen):** Dach mit Leuchtfläche über zwei Zapfsäuleninseln,
  Shop mit Glasfront, Werkstatt mit Garagentor, Reifenstapel.
- **Waldgürtel:** 347 Bäume (Kreuz-Modelle aus Timber Run, `modelscale` 2,6 bis 3,6) in
  zwei Reihen hinter dem Ring. Der Himmel reicht dafür jetzt bis ±10.240; die
  unsichtbare Grenze bleibt bei ±8.640.
- Alles in der Umgebung ist außerhalb der Fahrbereiche und ohne Einfluss auf die Routen.

## Pickups

- **CTF4** (`gametype "ctf4"`): pro Basis Raketenwerfer, Granatwerfer, Munition, große
  Gesundheit, Treibstoff, NOS; im Tunnel Schrotflinte; im Infield Plasma, Gesundheit;
  in der Halle Quad (Mitte), Railgun und gelbe Rüstung; NOS mitten auf jeder Geraden.
- **Rennen:** 24 Pickups entlang der Strecken. Waffen nur in Racing DM, Team Racing DM
  und Elimination; NOS, Treibstoff, Gesundheit und Rüstung in allen Rennmodi.

## Bauen

```text
python tools/maptools/make_floodlight.py
q3map2 -game quake3 -fs_basegame baseq3r -fs_basepath <repo> -meta -custinfoparms -keeplights baseq3r/maps/q3r_floodlight.map
q3map2 -game quake3 -fs_basegame baseq3r -fs_basepath <repo> -vis -saveprt baseq3r/maps/q3r_floodlight.map
q3map2 -game quake3 -fs_basegame baseq3r -fs_basepath <repo> -light -custinfoparms -fast -shade -filter -super 2 -bounce 1 baseq3r/maps/q3r_floodlight.map
python tools/maptools/make_floodlight.py --aasproxy
q3map2 -game quake3 -fs_basegame baseq3r -fs_basepath <repo> -bsp -custinfoparms baseq3r/maps/q3r_floodlight_aasproxy.map
bspc -forcesidesvisible -optimize -bsp2aas baseq3r/maps/q3r_floodlight_aasproxy.bsp
python tools/maptools/make_aas_proxy.py --checksum baseq3r/maps/q3r_floodlight_aasproxy.aas baseq3r/maps/q3r_floodlight.bsp
python tools/maptools/inject_lights.py baseq3r/maps/q3r_floodlight.map
```

Der Licht-Durchgang dauert mit den großen Spots und den Modellen in der Cloud rund 14 Minuten.

Der Generator schreibt die Map, `scripts/q3r_floodlight.shader` (und den Eintrag in
`shaderlist.txt`), `scripts/q3r_floodlight.arena`, die drei Entwurfs-BPDs,
`floodlight_layout.png` und `validation.json`.

Gebaut mit q3map2 aus NetRadiant Custom 20241217 und bspc von TTimo.

## Geprüft

- **Kompilieren:** kein Leak; 15.397 Brushes, 13.237 Flächen (Stufe 3a: 49.427), 33
  Lightmaps, 145 Lichter, BSP 26,7 MB; der Licht-Durchgang dauert in der Cloud rund 14
  Minuten.
- **Fahrbahn-Blöcke:** Seiten der Dreiecks-Prismen, die im Inneren der Fahrbahn liegen
  (zwischen den Streifen, die Diagonalen, Stöße zwischen zwei Blöcken), sind
  `common/caulk`; sichtbar bleiben die Außenkanten, die Enden jeder Straße und die Stöße
  zwischen Brückendeck und Rampe. Das waren rund 7.600 unsichtbare Flächen.
- **Draw-Surfaces pro Frame (Ultra, Linux/llvmpipe, Startaufstellung):** Spitze beim
  Laden 12.761 (Stufe 3a: 94.501), danach im Mittel rund 7.100 (Stufe 3a: rund 25.000).
- **Fahrbahn:** auf allen Straßen in 7 Spuren alle 4 Units abgetastet: keine Lücke, an
  keiner Blockgrenze ein Sprung über 1 Unit. Ecken näher als 2 Units an einer
  1024er-Blockgrenze (`_blocksize`) liegen genau darauf, sonst fällt ein Splitter des
  Brushes aus dem Blatt und lässt einen Spalt.
- **AAS:** über die Ersatzkarte (`make_floodlight.py --aasproxy`, siehe
  `docs/maps/aas_proxy.md`), weil bspc die Dreiecks-Fahrbahn nicht schafft (zu viele
  Brush-Seiten): 18.007 Areas, 4 Cluster. Die Ersatzkarte lässt die rein optischen
  Teile weg (Leitplanken, Pfosten, Zaunpfähle, Markierungen), sonst stürzt bspc ab.
- **BSP-Prüfung:** kein Startpunkt, keine Flagge und kein Pickup in einem Brush. Alle
  drei Routen auf Fahrhöhe frei (Mitte und beide Ränder), ebenso Boxengassen, Tunnel
  und Infield-Rampen.

## Offen

- CTF-Bots: Ob bspc die `func_static`-Sperren in die AAS übernimmt, ist offen. Wenn
  nicht, planen Bots im CTF über den gesperrten Ring; der Umweg ist aber nie kürzer.
