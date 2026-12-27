# Canyon Cruise (q3r_sk1)

Rundkurs durch einen Canyon für Racing, Team Racing und Elimination, von SystemKrash und
insellium. Neubau der Umgebung als Sandstein-Canyon: Strecke, Breiten, Checkpoints, Startplätze,
beide Streckenlängen, alle Entities und die BPDs bleiben. Erzeugt von
`tools/maptools/make_canyoncruise.py` (Python 3 + numpy + scipy + shapely + Pillow) aus der
alten Map `tools/maptools/src/q3r_sk1_orig.map`.

![Grundriss](overview.png)

## Stand: Probe (Stufe 1)

Der neue Fels steht rundum. Die Abschnitte 1 (Start) und 2 (Klamm nach dem Start) haben ihre
Besonderheiten schon: Felsdach über dem Startgrid, Klamm mit glatt ausgewaschenen Rillen und
Wänden, die sich oben zusammenneigen. Fluss, Bahnlinie, Hoodoos, Felsbogen, Mine, Trockental und
die Tafelberge im Hintergrund kamen in den Stufen 2 bis 5 dazu.

## Stufe 2: der Fluss

- **Verlauf:** Wasserfall von der inneren Hochebene am Ostende der langen unteren Geraden in ein
  Becken, das Bett an der Nordseite der Geraden, die **Furt** quer über die Straße dort, wo früher
  der Bach mit dem Metallsteg war, dann an der Südseite weiter, um die Ecke und die Westseite des
  Tals (Streckenlänge 1) hinauf, hinaus durch eine enge Schlucht, die sich aus dem Blick biegt.
- **Bett:** tief (Sohle −56, Wasser −8, in der Schlucht tiefer), Höhenfeld aus Dreiecksprismen,
  Böschungen bis auf Straßenhöhe; die Wände rücken dafür nach außen (der Korridor ist alter Canyon
  plus Flussbett), Strecke und Checkpoints bleiben.
- **Grenze:** eine niedrige Felskante zwischen Straße und Fluss (Clip plus raue Felshaut), außer an
  der Furt. Die Furt ist eine lange, weiche Senke (Kosinus über 270 Units zu jeder Seite, Sohle −14,
  6 Units Wasser), damit schnelle Autos nicht abheben. Oberhalb und unterhalb liegen
  Steinreihen mit einem niedrigen Clip dahinter: man fährt durch, nicht den Fluss entlang. Die alten
  Blöcke am Fluss sind weg. Die Furt richtet sich nach der Straße: bis 70 Units neben der Straße
  ist es die flache Senke, ab 220 das tiefe Bett; die Steine liegen 150 neben der Straße auf dem
  Grund und nie auf der Fahrbahn. Auf der Felsseite reicht das Bett unter Wasser bis an die Wand.
- **Wasser:** eigener Shader `q3r_canyoncruise/river` (wie `q3r_water_pool`, schlammig, ohne
  Oberflächenlicht), Wasserfall `q3r_canyoncruise/falls` (gedimmtes `q3r_waterfall`), Gischt
  `rally_fx_spray` und Rauschen (`sound/world/waterfall`) am Becken.
- Die alten Bodenbrushes unter dem Fluss (auch der Caulk-Unterboden, der das Wasser sonst
  verdeckt hätte) werden ausgeschnitten und ohne das Flussbett neu gesetzt; der Metallsteg samt
  Rampen ist weg, an seiner Stelle wieder Straße.

## Stufe 3: die stillgelegte Erzbahn

- Auf halber Wandhöhe (Schienen bei z 326) läuft eine alte Bahn durch den inneren Fels: je ein
  Tunnelportal in beiden Wänden von Abschnitt 4, dazwischen eine Stahl-Fachwerkbrücke über die
  Strecke, deren Mitte eingestürzt ist (ein Träger hängt schräg nach unten), und auf der anderen
  Seite des Blocks ein Portal in der Westwand des Abschnitts von Checkpoint 6 nach 7 mit einer
  Galerie in der Wand, Gleis, Felsbrocken am Ende und einem alten Erzwagen.
- Portale und Galerie sind Aussparungen im Felsnetz (zusätzliche Zeilen bei 325/327 und 467/469
  für glatte Böden und Decken), davor Holzrahmen, hinten vernagelte Bretter, Gleis bis zu den
  Brettern. Alles liegt über dem Clip-Deckel (291) oder im Fels: nichts davon steht im Fahrraum.
- Texturen: ambientCG **Rust009** (Stahl, Schienen, Wagen), **Planks039** (Schwellen, Bretter),
  **Wood035** (Rahmen), alle CC0.

## Stufe 4: Felsbogen, Texturen

- Ein natürlicher Sandsteinbogen spannt bei x 900 über die obere Gerade (Abschnitt 5): Unterkante
  von 440 an den Wänden bis 590 in der Mitte, oben etwa 720, die Enden stecken im Fels.
- Drei Hoodoos (430 bis 560 hoch, gebänderte Säule, dünner Hals, harte Kappe) stehen auf der Kante
  über dem Kreisverkehr. Auf der Insel selbst geht es nicht: die Ideallinie führt darüber.
- Texturen: wo die Abbildung nach (Weg entlang der Wand, Höhe) strecken würde (Tunneldecken,
  Laibungen, Unterseiten), nimmt der Fels die Weltprojektion nach der Hauptachse der Normalen;
  ebenso Steine, Felskante am Fluss, Blöcke, Bahn und Bogen.

## Stufe 5: Mine, Trockental, Tafelberge, AAS

- **Mine:** Die Galerie endet nicht mehr im Geröll, sondern an einem Stollenmundloch mit
  Holzrahmen. Oben auf der Kante darüber steht der hölzerne Förderturm mit Seilscheibe,
  Schrägstrebe und einem Erzbunker; man sieht ihn von der oberen Geraden und aus dem Tal.
- **Trockental:** Im Tal (Abschnitt 10) liegt statt Gras sonnengebleichter Kies mit derselben
  Fahrphysik (Schmutz, Staub). Zwölf Kakteen stehen am Rand, mindestens 190 Einheiten von beiden
  Bot-Linien entfernt und nie im Fluss.
- **Tafelberge:** Sieben flache Tafelberge mit Schutthang, senkrechter Wand und Deckplatte stehen
  am Horizont und ragen über die Canyonkante. Sie sind nichtsolid und haben grobe Lightmaps.
- **AAS:** neu gebaut. bspc schafft die volle Map nicht (152.000 Dreiecke, Absturz), deshalb baut
  `tools/maptools/make_canyoncruise_aasproxy.py` eine leichte Ersatz-Map: ohne Felsmodelle (die
  Wände sind die Clip-Prismen, die bleiben), das Flussbett aus rund 9.000 Dreiecksprismen als
  655 achsparallele Klötze auf einem 32er-Raster, Höhen auf 4 Einheiten aufgerundet. bspc braucht
  darauf etwa 30 Sekunden.

## Was bleibt, was geht

- Bleibt: Boden, Straße, Checkpoints, Startplätze, Schilder, `func_static` mit
  `onlyTrackLength`, Regen, Musik, Himmel, der Clip-Deckel bei 291.
- Die niedrigen Holzklötze auf der Strecke stehen an derselben Stelle: Kollision als Clip-Brush wie
  vorher, darüber eine raue Sandsteinhaut (Modell, ein paar Units Spiel nach außen).
- Ton: Der Dauer-Regen (21 Lautsprecher und `music`) ist raus, den Regen spielt das Wettersystem nur,
  wenn es regnet. Sieben der Lautsprecher spielen leisen Wind (`sound/world/wind1`, `wind2`).
- Weg: die alten Holzwände samt Deckeln, die hohlen Himmelskästen, die Clip-Kästen über den
  Blöcken, die Sprungrampe nach dem Kreisverkehr, die Leiter und der Durchbruch (die Abkürzung
  konnten Bots nicht fahren) und die Lampe darin.

## Bauweise

- **Wandfuß:** die Wandlinie der alten Map (Boden minus alte Wände, Lücken geschlossen),
  kleine Schlaufen herausgeschnitten (die alte Linie berührte sich an der Inselspitze selbst und faltete dort den Fels), vereinfacht, mit Chaikin geglättet, alle 56 Units ein Punkt.
- **Kollision:** unsichtbare Clip-Prismen genau entlang dieses Fußes, 48 tief in den Fels, bis
  über den Deckel. Was man sieht, ist was man trifft: Unter 291 steht der Fels nie vor dem Fuß
  und höchstens 12 (unten) bis 48 (oben) Units dahinter.
- **Fels:** OBJ-Modelle (`models/mapobjects/q3r_canyoncruise/rock_*.obj`, je ein
  `misc_model`), von q3map2 als Meta-Flächen mit Lightmap ins BSP gebacken. Waagerechte
  Schichten, die im ganzen Canyon gleich liegen: harte als fast senkrechte Wand, weiche als
  Rücksprung, die Wand tritt nach oben treppenartig zurück, dazwischen Simse. Senkrechte Klüfte,
  große Buchten und Pfeiler weiter oben. Oben eine Kappe zurück aufs Plateau.
- **Plateau:** grobes Höhenfeld hinter der Kante. **Vis:** strukturelles Caulk in den
  Felsmassen. **Himmel:** neuer Kasten um alles.
- Hinweis: q3map2 liest OBJ als Y-oben und dreht nach Z-oben; der Generator schreibt deshalb
  `(x, z, -y)`.

## Texturen

- `sandstone.jpg`: Foto ambientCG **Rock029** (CC0) mit darübergelegter waagerechter Schichtung.
- `ledge.jpg`, `plateau.jpg`: Foto ambientCG **Ground088** (CC0).
- `strata.jpg`: Farbbänder der Schichten nach Höhe mit Wüstenlack-Streifen, als zweite Stufe
  (`GL_DST_COLOR GL_SRC_COLOR`, Mittelgrau neutral).
- Die Originalfotos liegen in `tools/maptools/src/ambientcg/`.

## Bauen

```text
python tools/maptools/make_canyoncruise.py
q3map2 -game quake3 -fs_basegame baseq3r -fs_basepath <repo> -meta -custinfoparms -keeplights baseq3r/maps/q3r_sk1.map
q3map2 -game quake3 -fs_basegame baseq3r -fs_basepath <repo> -vis -saveprt baseq3r/maps/q3r_sk1.map
q3map2 -game quake3 -fs_basegame baseq3r -fs_basepath <repo> -light -custinfoparms -fast -shade -filter -super 2 -bounce 1 baseq3r/maps/q3r_sk1.map
python tools/maptools/make_canyoncruise_aasproxy.py
q3map2 -game quake3 -fs_basepath <repo> -fs_game baseq3r -bsp -meta -custinfoparms baseq3r/maps/q3r_sk1_aasproxy.map
bspc -forcesidesvisible -optimize -bsp2aas baseq3r/maps/q3r_sk1_aasproxy.bsp
python tools/maptools/make_aas_proxy.py --checksum baseq3r/maps/q3r_sk1_aasproxy.aas baseq3r/maps/q3r_sk1.bsp
```

Die `q3r_sk1_aasproxy.*` sind Zwischenstände und werden nicht eingecheckt.

bsp etwa 2 s, vis etwa 1 min, light etwa 1 min (2 Threads). Rund 95.000 Felsdreiecke, BSP etwa
13 MB, 46 Lightmaps. Die AAS kommt aus der Ersatz-Map (siehe Stufe 5) und
muss nach jedem Neubau der BSP wenigstens die neue Prüfsumme bekommen.
