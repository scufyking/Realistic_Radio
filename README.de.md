# Realistic Radio

[English](README.md) · **Deutsch**

Echtes, regionales Radio für **Euro Truck Simulator 2**, als einzelne native Plugin-DLL.
Während du fährst, erkennt das Plugin, in welcher Region du bist, und spielt die echten Internet-Radiosender dieser Region. Bei schwachem Empfang rauscht es, an der Grenze wechselt der Sender mit sanftem Übergang.

Von **ScufyKing**. Das ganze Radio läuft im Spiel:

- keine Server-EXE, kein Hintergrundprogramm
- kein Browser, keine Webseite, kein lokaler HTTP-Server
- kein Python oder Node.js für Spieler
- keine Änderung an Spieldateien

Eine einzige Datei, `realistic-radio.dll`, in den `plugins`-Ordner des Spiels kopieren, ETS2 starten, das Radio läuft. Senderdaten und Sounds stecken in der DLL.

> **Version 1.9.0** · [Änderungen](CHANGELOG.md#changelog-deutsch)
>
> **Stand:** Getestet in ETS2 1.61 (Windows x64) mit mehreren MAN- und Scania-Modellen sowie Mod-LKW: Das Plugin wird geladen, liest die LKW-Position, wechselt Sender nach Region, spielt Ton ab und zeigt Sender und Lautstärke auf dem Navi-Bildschirm. Daten für American Truck Simulator sind enthalten, ATS ist aber ungetestet.

---

## Inhalt

- [Funktionen](#funktionen)
- [Installation](#installation)
- [Bedienung](#bedienung)
- [Scufy OS](#scufy-os)
- [Einstellungsmenü (Strg + 0)](#einstellungsmenü-strg--0)
- [Einstellungen](#einstellungen)
- [USB / CD: eigene Musik](#usb--cd-eigene-musik)
- [Eigene Sender hinzufügen](#eigene-sender-hinzufügen)
- [Sprachen](#sprachen)
- [Fehlersuche](#fehlersuche)
- [Bekannte Einschränkungen](#bekannte-einschränkungen)
- [Wie es funktioniert](#wie-es-funktioniert)
- [Selbst kompilieren](#selbst-kompilieren)
- [Projektstruktur](#projektstruktur)
- [Lizenz und Danksagung](#lizenz-und-danksagung)

---

## Funktionen

- **Sender nach Standort.** Rund 2.100 Internet-Radiosender, zugeordnet zu 2.064 Städten auf der Grundkarte, den DLC-Karten und vielen Karten-Mods (ProMods, RusMap und weitere).
- **Auto-Lautstärke:** wird wie ein echtes Autoradio bei höherem Tempo automatisch lauter (einstellbar, standardmäßig aus).
- **Realistische Reichweite und Umschaltung.** Jede Stadt hat eine Sendereichweite; an Grenzen überlappen Regionen. Das Radio bleibt auf dem gehörten Sender, solange er empfangen wird, und wechselt erst dann in eine andere Region (oder auf Wunsch, sobald eine andere Region deutlich besser empfangen wird). Dasselbe Programm aus mehreren Regionen (z. B. SWR1 BW / SWR1 Rheinland-Pfalz, ENERGY Stuttgart / ENERGY München) gilt als ein Sender: Das Radio bleibt einfach drauf.
- **FM und DAB+.** Band wechseln wie im echten Radio: FM mit Rauschen bei schwachem Empfang, DAB+ mit größerer Reichweite, ohne Rauschen und mit den typischen Aussetzern am Rand des Empfangsgebiets.
- **Stationstasten 1–9** auf dem Nummernblock wie im Autoradio: gedrückt halten speichert, kurz drücken wählt – vorbelegt mit den Sendern, die du beim Start empfängst.
- **Empfang und Rauschen.** Je weiter du von einer Region entfernt bist, desto mehr rauscht es, und bei schwachem Signal setzt der Ton ab und zu aus.
- **Sanfte Übergänge** mit Umschaltgeräusch.
- **Scufy OS (neu in 1.8.0):** ein Infotainment-System auf dem Navi wie CarPlay im Auto – Startbildschirm mit Apps, Leiste mit Uhr und Route, Apps für Navigation, Radio, Musik, Einstellungen und die Add-ons. Steuerung mit Lenkrad-Knöpfen oder per Maus direkt auf dem Navi (siehe [Scufy OS](#scufy-os)).
- **Radio-Seite auf dem Navi-Bildschirm.** Mit **Einfg** zwischen Navigation und einer dauerhaften Radio-Seite umschalten, die Sender bzw. Titel live anzeigt.
- **Anzeige auf dem Navi-Bildschirm im LKW.** Bei jedem Senderwechsel erscheinen Logo, Sendername, Land, Empfang und „Sender 3 / 12“ für ein paar Sekunden auf dem Navi-Bildschirm im Cockpit, bei Lautstärkeänderungen ein Lautsprechersymbol, eine große Prozentzahl und ein Balken aus 20 Segmenten; danach ist die Navigation wieder da. Funktioniert in LKW mit modernem Infotainment-/Navi-Bildschirm (getestet: mehrere MAN- und Scania-Modelle sowie Mod-LKW; siehe „Anzeige auf dem Cockpit-Bildschirm“).
- **Songtitel live.** Interpret und Titel des Songs, den der Sender gerade spielt, erscheinen auf dem Navi – genau dann, wenn der Song in dem, was du hörst, wechselt, und laufen bei langen Titeln durch (Einstellungsmenü → Radio → **Songtitel live**).
- **Acht Designs für den Navi-Bildschirm** – darunter ein **klassisches LKW-Radio** (Blende mit CD-Schacht, Drehknöpfen, Stationstasten und grünem LCD mit Punktmatrix-Schrift), ein **Smart-Dashboard** (Symbolleiste, großes Logo, Songtitel in der Akzentfarbe) und eine **Senderliste** (die Stationstasten als Logo-Kacheln, wie bei einem modernen Infotainment-System).
- **Eigene Styles:** Eine JSON-Datei im Ordner `realistic-radio\styles\` legt Aufbau, Farben, Schrift und auf Wunsch ein Hintergrundbild fest – sie erscheint im Einstellungsmenü neben den eingebauten Designs (siehe [Eigene Styles](#eigene-styles-styles)).
- **Ton aus der Kabine (Beta).** Das Radio kann im Soundsystem des Spiels laufen statt direkt über das Windows-Gerät: Es klingt dann wie das Spielradio – mit Kabinen-Akustik, lauter bei offenem Fenster, leiser außerhalb des LKWs, und die Radio-Lautstärke des Spiels gilt (Einstellungsmenü → Radio → **Ton ausgeben** → *Kabine des Spiels*).
- **Leiser außerhalb des LKWs:** Gehst du vom LKW weg (z. B. mit einem Lauf-Mod), klingt das Radio gedämpft durch die Kabine und wird mit der Entfernung leiser; bei offenem Fenster kommt mehr durch und es ist weiter zu hören.
- **Zusammenspiel mit dem Radio des Spiels:** Solange Realistic Radio spielt, ist das eingebaute Radio des Spiels stumm – es laufen nie zwei Radios gleichzeitig; ist Realistic Radio aus oder pausiert, ist das Spielradio wieder da.
- **Die Anzeige dimmt nachts (Beta):** Mit eingeschaltetem Licht folgt die Radioanzeige auf dem Navi der Helligkeit des Armaturenbretts, statt mit voller Helligkeit zu blenden.
- **Virtuelles Handy:** ein Smartphone in der Bildschirmecke (**Umschalt + Einfg**, wie bei GTA) mit Nachrichten, Anrufen vom Disponenten (gesprochen von einer Windows-Stimme, mit Klingelton), dem aktuellen Auftrag mit kleiner Karte und Musik aus deinen Ordnern, die als Bluetooth eingestellt sind. Auf dem Navi erscheinen „Verbunden“, Nachrichten und eingehende Anrufe wie Benachrichtigungen auf dem Smartphone; der Kunde meldet sich, wenn die Lieferzeit knapp wird, die Polizei bei jedem Bußgeld. Jedes LKW-Preset kann eigene Handy-Einstellungen haben (Einstellungsmenü → **Handy**).
- **Radio-Speicher je LKW** (optional): Jeder LKW merkt sich eigene Sender, Favoriten, Lautstärke, Quelle und USB-Titel.
- **LKW-Presets:** Position und Design der Navi-Anzeige lassen sich pro LKW speichern; das passende Preset lädt automatisch über die LKW-ID aus der Telemetrie.
- **Startbildschirm** beim Einschalten der Zündung: Der Hersteller des LKWs wird auf Schwarz eingeblendet, wie bei modernen Infotainment-Systemen (eigene Logo-Bilder möglich).
- **Optionales Popup-Overlay** (standardmäßig aus): ein Panel oben im Bild (bei FM mit der Frequenz, z. B. „94,3 MHz“) oder ein Display im Autoradio-Stil. Funktioniert auch im Vollbild.
- **Radio nur bei eingeschalteter Zündung** (oder nur bei laufendem Motor, oder immer; einstellbar).
- **Steuerung per Tastatur und Controller**, frei belegbar.
- **Einstellungsmenü im Spiel** (**Strg + 0**) mit Maus und Tastatur: Lautstärke, Empfang, Navi-Anzeige, Overlay, USB/CD und Tastenbelegung, ohne die JSON-Datei zu bearbeiten.
- **Favoriten pro Land.**
- **USB / CD-Modus für eigene Musik.** Musikdateien in den Ordner `realistic-radio\usb\` legen; jeder Unterordner ist ein eigener USB-Stick bzw. eine eigene CD. **Pos1** schaltet durch: Radio → USB 1 → USB 2 → … → Radio. Titel, Interpret, Album, Cover, Titelnummer und Spielzeit erscheinen auf dem Navi-Bildschirm.
- **Eigene Sender** in einer separaten Datei, die bei Updates erhalten bleibt.
- **Automatische Wiederverbindung**, wenn ein Stream abbricht.
- **Spielt MP3-, AAC- und HLS-Streams** (MP3 mit eingebautem Decoder, AAC/HLS über Windows Media Foundation) sowie lokale Audiodateien.

## Installation

**Voraussetzungen:** Windows 10 oder 11 (64 Bit), Euro Truck Simulator 2 (64 Bit), Internetverbindung für die Streams.

1. `realistic-radio.dll` herunterladen.
2. Den Plugin-Ordner des Spiels öffnen:
   `…\steamapps\common\Euro Truck Simulator 2\bin\win_x64\plugins\`
   Gibt es den Ordner `plugins` noch nicht, lege ihn an.
3. `realistic-radio.dll` hineinkopieren. Das ist alles – weitere Dateien braucht es nicht.
4. Andere Radio-Plugin-DLLs aus diesem Ordner entfernen (z. B. eine ältere `local-radio-native.dll` oder `local-radio.dll`), damit nicht zwei Radios gleichzeitig spielen.
5. ETS2 starten. Das Spiel fragt, ob „erweiterte SDK-Funktionen“ erlaubt werden sollen; mit **OK** bestätigen.

Beim ersten Start legt das Plugin neben der DLL den Ordner `realistic-radio\` an und entpackt Senderdaten und Sounds dorthin. Das Radio startet automatisch, sobald der LKW eine Position hat und die Zündung an ist.

Danach sieht der Ordner so aus (alles außer der DLL wird automatisch angelegt):

```
plugins\
├── realistic-radio.dll
└── realistic-radio\
    ├── ets2.json                    Sender- und Städtedaten (ETS2, aus der DLL)
    ├── ats.json                     Sender- und Städtedaten (ATS, aus der DLL)
    ├── custom-stations-ets2.example.json   Beispiel für eigene Sender
    ├── custom-stations-ets2.json    deine eigenen Sender (optional, legst du selbst an)
    ├── audio\                       Rauschen und Umschaltgeräusch (aus der DLL)
    ├── realistic-radio.json         Einstellungen (wird beim ersten Start angelegt)
    ├── favourites-ets2.json         deine Favoriten (wird automatisch angelegt)
    ├── trucks-ets2.json             Radio-Speicher je LKW (wenn eingeschaltet)
    ├── tunnels-own.json             eigene Tunnel (Tunnel-Taste, optional)
    ├── usb\                         deine eigene Musik für den USB/CD-Modus (legst du hinein)
    ├── logos\                       heruntergeladene Senderlogos und Cover (Zwischenspeicher)
    ├── truck-logos\                 Logos für den Startbildschirm (mitgelieferte + eigene): ein Ordner pro Hersteller (man\, scania\, …) oder Mod-LKW
    └── realistic-radio.log          Logdatei
```

**Aktualisieren:** ETS2 beenden und `realistic-radio.dll` ersetzen. Enthält die neue DLL neuere Senderdaten, ersetzt sie beim nächsten Start `ets2.json`, `ats.json` und die Sounds. Einstellungen, Favoriten, eigene Sender und Logos bleiben unangetastet.

**Umstieg von „ETS2 Local Radio Native“** (der frühere Name): `realistic-radio.dll` nach `plugins` kopieren und `local-radio-native.dll` löschen. Beim ersten Start werden Einstellungen, Favoriten, eigene Sender und gespeicherte Logos automatisch aus dem alten Ordner `local-radio\` übernommen; danach kannst du auch diesen Ordner löschen.

**Deinstallieren:** `realistic-radio.dll` und den Ordner `realistic-radio` löschen.

### Zusammen mit Trucker Chat

**Trucker Chat** (Stream-Livechat von Twitch / YouTube auf dem Navi, ebenfalls von ScufyKing) läuft als eigenes Plugin neben Realistic Radio: `realistic-radio.dll` und `trucker-chat.dll` liegen beide in `plugins\`.

- **Ab 1.4.3 zeichnet Realistic Radio den Chat mit.** Trucker Chat (ab 0.1.1 Alpha) erkennt das Radio beim Start und hängt sich dann nicht selbst an Direct3D, sondern gibt seine Bilder an das Radio weiter. Zwei Hooks an denselben Stellen konnten das Spiel abstürzen lassen; jetzt gibt es nur noch einen. Im `trucker-chat.log` steht dann `Realistic Radio: linked`.
- Der Chat zeichnet dort, wo das Radio zeichnet: Zeichenfläche, Bereich und Drehung kommen aus den LKW-Presets des Radios, der Navi-Bereich wird nur einmal eingestellt.
- Zeigt das Radio gerade eine Karte (Senderwechsel, Lautstärke, Start-Logo), erscheint die Chat-Nachricht danach. Ist die Radioanzeige dauerhaft eingeblendet, liegt der Chat darüber.
- Was man im Chat-Menü (**Strg + 9**) tippt, steuert das Radio nicht.
- Für Entwickler: Die Schnittstelle (`rr_api_version`, `rr_chat_screen_image` …) ist in `src/PluginApi.cpp` beschrieben.

## Bedienung

| Aktion | Standardtaste | Einstellung in `realistic-radio.json` |
|---|---|---|
| Nächster Sender | → (Pfeil rechts) | `keys.next` |
| Vorheriger Sender | ← (Pfeil links) | `keys.previous` |
| Stopp / Start | Ende | `keys.stop` |
| Lauter (5-%-Schritte) | ↑ (Pfeil hoch) | `keys.volumeUp` |
| Leiser (5-%-Schritte) | ↓ (Pfeil runter) | `keys.volumeDown` |
| Aktuellen Sender als Favorit für dieses Land speichern | Pause | `keys.makeFavourite` |
| Zum Favoriten | – | `keys.goToFavourite` |
| Stumm | – | `keys.mute` |
| Overlay einblenden | – | `keys.showOverlay` |
| Quelle wechseln: Radio → USB 1 → USB 2 → … → Radio | Pos1 | `keys.source` |
| Nächster / vorheriger USB bzw. CD | – | `keys.nextDisc`, `keys.previousDisc` |
| Navi-Bildschirm: Navigation ↔ Radio-Seite | Einfg (Insert) | `keys.screenPage` |
| Einstellungsmenü öffnen | Strg + 0 **oder** Strg + F1 | `keys.menu`, `keys.menu2` |
| Band: FM ↔ DAB+ | Umschalt + Pos1 | `keys.band` |
| Stationstasten 1–9: kurz = wählen, halten = speichern | Num 1–9 | `keys.memory1` … `keys.memory9` |
| Frequenz-Radio: 0,1 MHz höher / tiefer | Umschalt + → / Umschalt + ← | `keys.tuneUp`, `keys.tuneDown` |
| Eigenen Tunnel markieren (am Anfang und am Ende drücken) | – | `keys.tunnelMark` |
| Handy öffnen / schließen | Umschalt + Einfg | `keys.phone` |

„Nächster“ und „Vorheriger“ schalten durch alle Sender aller Regionen, die du gerade empfängst; dasselbe Programm aus mehreren Regionen kommt nur einmal vor. Im USB/CD-Modus haben die Tasten eine andere Bedeutung, siehe [USB / CD](#usb--cd-eigene-musik).

Tasten reagieren nur, wenn ETS2 das aktive Fenster ist. So stören sie keine anderen Programme.

Sind die Pfeiltasten in ETS2 auch zum Fahren oder für Menüs belegt, passiert beides gleichzeitig. Dann andere Tasten oder eine Kombination wie `"Ctrl+Right"` verwenden.

**Tasten ändern im Spiel:** **Strg + 0** öffnet das [Einstellungsmenü](#einstellungsmenü-strg--0). Auf der Seite **Tasten** das Feld einer Funktion anklicken und die neue Taste, Tastenkombination oder den Controller-Knopf drücken.

### Kein Empfang im Tunnel

Fährt man in einen Tunnel, verliert das Radio wie ein echtes den Empfang: **FM** geht innerhalb von etwa zwei Sekunden ins Rauschen über, **DAB+** stottert kurz und ist dann still; an der Ausfahrt kommt das Programm zurück. USB / CD spielt weiter. Kurze Unterführungen und Brücken zählen nicht – nur überdachte Strecken ab 200 m.

Die Tunnel stammen aus den Datenbanken von **ETS2 Tunnel Radio** von Tal (bohbotoly, MIT-Lizenz, siehe NOTICE.md), erstellt aus den Kartendaten des Spiels: **ETS2 1.60 mit allen Karten-DLCs** (4.238 Tunnelstücke) und **ProMods 2.83 + Middle-East** (5.446). Das Plugin liest `game.log.txt` im Dokumente-Ordner und nimmt die ProMods-Datenbank, wenn ProMods geladen ist. Für Map-Mods oder einen fehlenden Tunnel eine Taste für **Eigenen Tunnel markieren** belegen (Seite Tasten), an der Tunneleinfahrt drücken und an der Ausfahrt nochmal – der Tunnel wird in `realistic-radio\tunnels-own.json` gespeichert. Einstellungsmenü → Empfang → **Kein Empfang im Tunnel** schaltet es ab. Für ATS gibt es keine Tunnel-Datenbank (eigene Tunnel gehen).

### Frequenz-Radio (wie früher)

Einstellungsmenü → Radio → **Senderwahl (FM): Frequenz**. Jeder Sender hat eine UKW-Frequenz, und das Radio bleibt auf der eingestellten Frequenz – wie ein Autoradio vor RDS:

- **Weiter / Zurück** suchen die nächste Frequenz mit Sender, **Umschalt + → / ←** stellen in 0,1-MHz-Schritten ein (auf einer leeren Frequenz rauscht es nur).
- Das Navi zeigt die Frequenz, z. B. „94,7 MHz“.
- Fährt man weiter, kann der Sender auf der Frequenz im Rauschen verschwinden oder **ein anderer Sender übernimmt die Frequenz**.
- An Grenzen können zwei Sender auf derselben Frequenz liegen: Der schwächere **kommt ab und zu ein paar Sekunden durch**, mit zusätzlichem Rauschen.
- **Stationstasten speichern die Frequenz**, nicht den Sender: In einer anderen Gegend spielt die Taste, was dort auf dieser Frequenz gesendet wird.
- **RDS-AF** (standardmäßig aus) lässt das Radio dem Programm auf seine Frequenz in der nächsten Gegend folgen, wie ein modernes Radio.

Echte Frequenzen lassen sich in `frequencies-ets2.json` / `frequencies-ats.json` eintragen (siehe unten); die übrigen Frequenzen plant das Plugin selbst (jedes Mal gleich; Sender einer Region teilen sich nie eine Frequenz, benachbarte Regionen meiden sich meistens). Eigene oder korrigierte Frequenzen lassen sich in der Datei für eigene Sender mit `"frequency": 94.7` eintragen. DAB+ hat keine Frequenzen: Bei DAB+ gilt die Senderliste.

#### Echte Frequenzen (`frequencies-ets2.json` / `frequencies-ats.json`)

Beim ersten Start legt das Plugin diese Datei im Ordner `realistic-radio` an. Sie enthält alle Sender des Spiels, nach Regionen sortiert, jeder mit einem leeren Eintrag:

```
"wenatchee": {
    "94.3 Jack FM": "94.3",
    "560 KPQ": "560 AM",
    "The Bull 94.7": ""
}
```

- `"94.3"` (UKW in MHz) oder `"560 AM"` (AM in kHz) eintragen. Leer `""` = das Plugin plant wie bisher eine Frequenz.
- Einträge haben Vorrang vor allem anderen (auch vor `"frequency"` in der Datei für eigene Sender). Sie gelten ab dem nächsten Start: Popup, Navi und Frequenz-Radio zeigen die echte Frequenz; AM-Sender erscheinen als „560 kHz AM“ (auf der UKW-Skala bleiben sie über eine geplante Frequenz erreichbar).
- Neue Sender kommen beim nächsten Start automatisch dazu; deine Einträge werden nie gelöscht. Hat die Datei einen Fehler, bleibt sie unverändert und das Log meldet `parse error`.
- **Schick mir gern deine ausgefüllte Datei** (SCS-Forum oder GitHub) – gesammelte Frequenzen kommen für alle ins Plugin.

### Stationstasten (Nummernblock)

Wie die Stationstasten im Autoradio: Eine Taste auf dem Nummernblock (1–9) **1,5 Sekunden gedrückt halten**, und der aktuelle Sender ist darauf gespeichert; **kurz drücken** stellt ihn ein. Neben einem gespeicherten Sender zeigt das Navi „Taste 3“. Ist der gespeicherte Sender dort, wo du gerade fährst, nicht zu empfangen, nimmt das Radio dasselbe Programm aus einer anderen Region (SWR1 BW → SWR1 Rheinland-Pfalz) oder meldet „nicht in Reichweite“. Einstellungsmenü → Radio: Stationstasten abschalten oder die Haltezeit ändern; die Tasten selbst lassen sich auf der Seite Tasten ändern. Num-Lock muss an sein (ohne Num-Lock meldet Windows die Nummernblock-Tasten als Ende, Pfeiltasten usw.). Mit **Radio-Speicher je LKW** hat jeder LKW eigene Stationstasten.

Die Tasten sind **vorbelegt**: Beim ersten Start bekommen sie die neun am besten empfangenen Sender dort, wo du gerade bist (je Programm einer). Einstellungsmenü → Radio → **Stationstasten neu belegen** belegt sie neu mit den Sendern in Reichweite – praktisch in einem neuen Land.

Alternativ lassen sich die Tasten weiterhin in der Datei eintragen. **Tastennamen** sind die .NET-Tastennamen: Buchstaben `A`–`Z`, Ziffern `0`–`9`, `F1`–`F24`, `NumPad0`–`NumPad9`, `PageUp`, `Next` (= Bild ↓), `Home`, `End`, `Insert`, `Delete`, `Up`, `Down`, `Left`, `Right`, `Pause`, `Space`, `Oemplus`, `OemMinus`, `Add`, `Subtract`, `MediaNextTrack`, `MediaPlayPause` und weitere. Kombinationen gehen auch, z. B. `"Ctrl+Shift+R"`; dabei erst Strg / Umschalt / Alt drücken, dann die Taste. Ein leerer Wert `""` schaltet eine Taste ab.

**Controller:** Jeder angeschlossene Controller funktioniert – Lenkräder (auch aus mehreren Geräten wie bei Moza oder Fanatec: Basis, Lenkrad, Button-Box), Gamepads und Button-Boxen, mit bis zu 128 Knöpfen und dem Coolie-Hat (POV). Am einfachsten im Einstellungsmenü: Seite Tasten, in der Spalte **Controller** klicken und den Knopf drücken. In der Datei steht unter `buttons` `"Gerätename/12"` (Knopf 12 dieses Controllers, `"Gerätename/POV1 up"` für den Coolie-Hat), eine reine Zahl (ab 0 gezählt, beliebiger Controller; ältere Dateien) oder `-1` (keiner). Im Log stehen die gefundenen Controller (`Controller: … found`).

## Scufy OS

**Scufy OS** macht den Navi-Bildschirm im LKW zu einem Infotainment-System wie CarPlay oder Android Auto im Auto. Einschalten: Einstellungsmenü (**Strg + 0**) → Seite **Scufy OS** → **Scufy OS** an. Es braucht die Anzeige auf dem Navi (Seite Navi-Bildschirm) und läuft mit der Zündung.

- **Start:** Nach dem Start-Logo des LKWs erscheint kurz „Scufy OS“, dann der Startbildschirm (abschaltbar: **Startanimation**).
- **Leiste** am Rand (links oder rechts):
  - Uhrzeit und Wochentag des Spiels,
  - mit Route die Entfernung und Fahrzeit zum Ziel,
  - vier Knöpfe: Start, Navigation, Radio, Musik,
  - unten, was gerade spielt (antippen öffnet das Radio).
- **Apps:**

| App | Was sie zeigt |
|---|---|
| Navigation | die Navigation des Spiels, nur die Leiste liegt darüber |
| Radio | Senderlogo, Name, Songtitel, Land, Frequenz; Zurück / Pause / Weiter, Quelle, FM / DAB+, Lautstärke; die Stationstasten 1–9 zum Antippen. Bei USB / CD: Titel, Cover und Fortschritt |
| Musik | deine USB- / CD-Ordner zum Auswählen, mit Steuerung des laufenden Titels |
| Einstellungen | Akzentfarbe, Seite der Leiste, Startanimation, Mausgeschwindigkeit, Scufy OS ausschalten |
| Add-ons | Bus+, Aufträge+, Web-App (Spotify, YouTube …) und andere Add-on-Apps, im Querformat |

- **Navi-Taste (Einfg):** springt zwischen der Navigation und der App davor hin und her. Die zuletzt offene App kommt beim nächsten Start wieder.
- **Lautstärke und Benachrichtigungen** (Handy, Kunde, Polizei) erscheinen als Leiste oben über Scufy OS.

### Steuerung

> **Wichtig: Spiel nicht beenden, solange Handy, Einstellungsmenü oder die Scufy-OS-Steuerung offen sind.** In dieser Zeit hält Realistic Radio Maus und Tastatur vom Spiel fern. Bleibt das Spiel beim Beenden hängen (z. B. wegen eines anderen Plugins), kann Windows sonst kurz nicht mehr auf Maus und Tastatur reagieren. Also erst Handy / Menü schließen bzw. die Steuerung mit **Strg + Einfg** beenden, dann das Spiel verlassen. Ab 1.8.0 gibt das Radio Maus und Tastatur von selbst frei, wenn das Spiel geschlossen wird oder nicht mehr reagiert. Und **Strg + Alt + Entf** geht immer.

- **Lenkrad / Tasten:** Hoch, Runter, Links, Rechts, OK, Zurück und Startbildschirm sind eigene Funktionen. Am besten auf Knöpfe am Lenkrad oder an der Button-Box legen (Einstellungsmenü → Seite Scufy OS oder Tasten). Die Markierung springt dann von Knopf zu Knopf, OK öffnet bzw. drückt.
- **Maus / Steuerung (Strg + Einfg):** Danach bewegt die Maus einen Zeiger auf dem Navi im LKW, statt die Kamera zu drehen:
  - Linksklick tippt an, Rechtsklick geht zurück, das Mausrad blättert Listen.
  - Die Tastatur geht auch: Pfeile, Enter, Rücktaste, Pos1. In Suchfeldern von Add-ons wird getippt.
  - Ein farbiger Rahmen zeigt, dass die Steuerung an ist.
  - **Strg + Einfg** oder **Esc** gibt Maus und Tastatur ans Spiel zurück.
  - Die Lenkrad-Knöpfe fürs Radio gehen weiterhin.
- **Steuerung geht von selbst aus,** wenn das Navi 3 Sekunden lang nicht gezeichnet wird, zum Beispiel beim Aussteigen. Alt + Tab und der Task-Manager gehen immer.

Scufy OS ersetzt die Radio-Seite; die normale Senderanzeige auf dem Navi gibt es mit Scufy OS nicht. Ausschalten: in der App Einstellungen oder im Einstellungsmenü.

## Einstellungsmenü (Strg + 0)

> **Wichtig: Spiel nicht beenden, solange Handy, Einstellungsmenü oder die Scufy-OS-Steuerung offen sind.** In dieser Zeit hält Realistic Radio Maus und Tastatur vom Spiel fern. Bleibt das Spiel beim Beenden hängen (z. B. wegen eines anderen Plugins), kann Windows sonst kurz nicht mehr auf Maus und Tastatur reagieren. Also erst Handy / Menü schließen bzw. die Steuerung mit **Strg + Einfg** beenden, dann das Spiel verlassen. Ab 1.8.0 gibt das Radio Maus und Tastatur von selbst frei, wenn das Spiel geschlossen wird oder nicht mehr reagiert. Und **Strg + Alt + Entf** geht immer.

Die wichtigsten Einstellungen lassen sich direkt im Spiel ändern. **Strg + 0** (oder **Strg + F1**) öffnet das Menü in der Bildmitte; es lässt sich mit der Maus und mit der Tastatur bedienen.

| Seite | Inhalt |
|---|---|
| Radio | Lautstärke, Stumm, Radio an bei (Zündung / Motor läuft / immer), automatisch starten, Sprache des Menüs, **Band FM / DAB+** und seine Taste, **Stationstasten** an/aus und Haltezeit, **Senderwahl: Senderliste oder Frequenz**, **RDS-AF** |
| Empfang | Sendereichweite, Wechselschwelle, **Region wechseln** (erst wenn der Sender weg ist / bei besserem Empfang), **DAB+-Reichweite**, Auto-Lautstärke, Rauschen, Umschaltgeräusch, **kein Empfang im Tunnel**, Taste zum Markieren eigener Tunnel |
| Navi-Bildschirm | Anzeige an/aus, Anzeigedauer, **Design** (eingebaute und eigene Styles, Knopf zum Öffnen des Style-Ordners), **Start-Logo** an/aus, Dauer und Größe, **Größe von Schrift und Bildern**, **Größe des Senderlogos**, **Zeichenfläche** (falls die Anzeige doppelt erscheint), Radio-Seite dauerhaft, Taste für Navi ↔ Radio-Seite, **Testmodus**, **automatische Erkennung (Beta)** und Position der Anzeige (Bereich X / Y / Breite / Höhe, umdrehen, spiegeln) |
| Scufy OS | **Scufy OS** an/aus, Akzentfarbe, Seite der Leiste, Startanimation, Mausgeschwindigkeit, Taste für Maus / Steuerung und die Tasten / Lenkrad-Knöpfe für Hoch, Runter, Links, Rechts, OK, Zurück, Startbildschirm |
| Handy | **Virtuelles Handy** an/aus, Name des Handys, Ton, Handy-Taste, **Anrufe vom Disponenten** an/aus, Name des Anrufers, Sprachausgabe an/aus, Bußgelder als Nachricht, Testanruf, **Nachrichten vom Kunden** an/aus, wann (Spielminuten vor Ende der Lieferzeit), Absender, Nachrichtentext, Testnachricht. Textfelder: anklicken oder Enter, tippen, Enter übernimmt (Strg + V fügt ein) |
| LKW | Aktueller LKW (aus der Telemetrie), **Radio-Speicher je LKW**, **Start-Logo** (Auswahl, Vorschau, Logo-Ordner), neues Preset, aktives Preset, automatisch je LKW wechseln, verknüpfen / lösen, löschen, gespeichertes Preset laden |
| Popup-Overlay | Modus, Stil, Position, Größe, Anzeigedauer, Senderlogos |
| USB / CD | Modus an/aus, jeder Ordner ein eigener USB, Standard-Typ, Zufall, Wiederholen, Musikordner öffnen, Typ jedes Musikordners (USB, CD, SD-Karte, Kassette, Bluetooth, AUX) |
| Speicher | Höchstgröße des Logo-Speichers, Senderlogos laden, belegter Platz und Leeren, Logo-Ordner öffnen |
| Tasten | Taste und Controller-Knopf für jede Funktion |

- **Maus:** Seiten und Schalter anklicken, Schieberegler ziehen, Mausrad über Reglern und Auswahlfeldern. Auf der Seite Tasten ein Feld anklicken und die neue Taste oder den Controller-Knopf drücken; Rechtsklick löscht.
- **Tastatur:** ↑ / ↓ auswählen, ← / → ändern, Enter schaltet um bzw. startet die Tastenaufnahme, Tab / Bild ↑ / Bild ↓ wechselt die Seite, Entf löscht eine Tastenbelegung.
- Änderungen wirken sofort. **Speichern** schreibt sie in die `realistic-radio.json`, **Zurücksetzen** holt den gespeicherten Stand zurück, **Standard** setzt die aktuelle Seite auf die Standardwerte. **Esc** oder **✕** speichert und schließt.
- Mit **Neustart** markierte Einstellungen (Popup-Modus, Navi-Anzeige an/aus) wirken erst nach einem Neustart des Spiels.
- Solange das Menü offen ist, erreichen Tastatur und Maus das Spiel nicht; die Maus bewegt einen eigenen Mauszeiger im Menü.
- Alle weiteren Einstellungen (z. B. Navi-Bereich, Texte, Ordner) stehen wie bisher in der Datei, siehe unten.

## Einstellungen

Alle Einstellungen stehen in `realistic-radio\realistic-radio.json`. Die Datei wird beim ersten Start mit Standardwerten angelegt; ändere sie bei geschlossenem Spiel. Kommentare (`// …`) sind erlaubt.

### Radio

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `radius` | `7500` | Grund-Sendereichweite einer Stadt in Spielmetern |
| `threshold` | `0.15` | Wie viel besser eine andere Region empfangen werden muss, bevor automatisch gewechselt wird. `0` = sofort wechseln, `1` = nie |
| `whitenoise` | `true` | Rauschen bei schwachem Empfang |
| `transitionWhitenoise` | `true` | Umschaltgeräusch beim Senderwechsel |
| `volume` | `0.6` | Lautstärke von 0.0 bis 1.0 (wird automatisch gespeichert). Die Skala ist gehörgerecht: 50 % ist deutlich leiser als voll, 10 % sehr leise, 0 ist immer stumm |
| `autoVolume` | `0` | Auto-Lautstärke: lauter bei höherem Tempo (ab 30 km/h, voll bei 90 km/h). `0` = aus, `1` = bis +6 dB. Nie lauter als 100 % |
| `muted` | `false` | Stumm (wird automatisch gespeichert) |
| `autoPlay` | `true` | Automatisch losspielen |
| `powerSource` | `"ignition"` | `"ignition"` = nur bei Zündung an, `"engine"` = nur bei laufendem Motor, `"always"` = immer |
| `dataFile` | `""` | Andere Sender-/Städtedatei im Ordner `realistic-radio` (leer = `ets2.json` bzw. `ats.json`) |
| `onlyWhenGameFocused` | `true` | Tasten wirken nur, wenn das Spiel im Vordergrund ist |
| `reconnectMaxSeconds` | `30` | Maximale Wartezeit zwischen Verbindungsversuchen nach einem Stream-Abbruch |
| `source` | `"radio"` | Zuletzt gewählte Quelle, `"radio"` oder `"usb"` (wird automatisch gespeichert, beim Start fortgesetzt) |
| `mediaTrack` | – | Zuletzt gespielter USB-Titel (wird automatisch gespeichert) |
| `mediaResume` | – | Letzter Titel je USB / CD (wird automatisch gespeichert) |
| `menuLanguage` | `"de"` | Sprache des Einstellungsmenüs: `"de"`, `"en"`, `"ru"` (Russisch) oder der `CODE` einer Sprachdatei (siehe [Sprachen](#sprachen)) |
| `band` | `"fm"` | Band: `"fm"` (Rauschen bei schwachem Empfang) oder `"dab"` (DAB+: größere Reichweite, kein Rauschen, Aussetzer am Rand des Empfangsgebiets). Wird automatisch gespeichert |
| `dabRange` | `1.5` | Um wie viel weiter DAB+ reicht als FM (1,0–3,0) |
| `switchMode` | `"lost"` | `"lost"` = erst in eine andere Region wechseln, wenn der gehörte Sender nicht mehr empfangen wird; `"better"` = sobald eine andere Region um `threshold` besser empfangen wird (Verhalten bis 1.3) |
| `memoryButtons` | `true` | Stationstasten 1–9 (Nummernblock) |
| `memoryHoldSeconds` | `1.5` | Wie lange eine Stationstaste zum Speichern gehalten wird |
| `stationButtons` | – | Die gespeicherten Stationstasten (wird automatisch gespeichert; beim ersten Start mit den Sendern in Reichweite belegt) |
| `tuning` | `"list"` | FM: `"list"` = Weiter / Zurück schaltet durch die Sender in Reichweite; `"frequency"` = Frequenz-Radio wie früher (siehe unten) |
| `rdsAf` | `false` | Frequenz-Radio: dem Programm auf seine andere Frequenz folgen, wenn es weg ist (RDS-AF). `false` = wie früher: die Frequenz bleibt stehen |
| `tunedFreq` | – | Zuletzt eingestellte Frequenz in 0,1 MHz, z. B. `947` (wird automatisch gespeichert) |
| `audioOutput` | `"device"` | Wohin der Ton geht: `"device"` = Windows-Audiogerät (wie bisher), `"cabin"` = ins Soundsystem des Spiels auf dessen Radio-Bus (Beta): Kabinen-Akustik, Fenster, leiser außerhalb, die **Radio-Lautstärke** des Spiels gilt (steht sie in den Audio-Einstellungen des Spiels auf 0 %, ist das Radio stumm). Lässt sich das Soundsystem des Spiels nicht nutzen, bleibt der Ton auf dem Windows-Gerät (Log: `Game audio: …`). Einstellungsmenü → Radio → **Ton ausgeben** |
| `muteGameRadio` | `true` | Das eingebaute Radio des Spiels stummschalten, solange Realistic Radio spielt (Radio oder USB / CD). Ist Realistic Radio aus, stumm oder pausiert, ist das Spielradio wieder zu hören. Einstellungsmenü → Radio → **Spielradio stummschalten** |
| `outsideFade` | `true` | Leiser außerhalb des LKWs: Verlässt die Kamera die Kabine (z. B. zu Fuß mit einem Lauf-Mod, Außenkamera im Stand), klingt das Radio gedämpft durch die Kabine, schmaler und wird mit der Entfernung leiser; ein offenes Fenster lässt mehr durch. Während der Fahrt ändert sich nichts. Das Soundsystem des Spiels meldet, ob die Kamera in der Kabine ist, wo sie ist und wie weit die Fenster offen sind; die Entfernung wird ab dem Fahrersitz gemessen (Log: `Outside: left the cab`, `Outside: 12.0 m from the cab, …`). Einstellungsmenü → Radio → **Leiser außerhalb des LKWs** |
| `outsideDistance` | `40` | Meter ab der Kabine, bis das Radio draußen nicht mehr zu hören ist (bei offenem Fenster doppelt so weit). Einstellungsmenü → Radio → **Hörweite draußen** |
| `gameBus` | `"bus:/radio"` | Nur bei `"cabin"`: der Sound-Bus des Spiels, auf dem das Radio läuft (nur in der JSON-Datei; das Log listet beim Start alle Busse: `Game audio: buses …`) |
| `songTitle` | `true` | Songtitel des Senders live auf dem Navi (und im Punktmatrix-Display). Kommt aus dem Stream (ICY `StreamTitle`) und wechselt genau dann, wenn der Song im Ton wechselt; bei AAC-Streams wird er alle 20 s abgefragt. Sender ohne Titel zeigen keinen |
| `tunnelSignal` | `true` | Kein Empfang im Tunnel (FM: Rauschen, DAB+: Aussetzer, dann Stille) |
| `screenPage` | `"navi"` | `"radio"` = Radio-Seite dauerhaft auf dem Navi-Bildschirm (wird mit der Taste `screenPage` umgeschaltet und gespeichert) |

### Overlay (`"overlay": { … }`)

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `style` | `"panel"` | `"panel"` = Info-Panel mit Logo, `"radio"` = Autoradio-Display mit Punktmatrix (siehe unten) |
| `mode` | `"off"` | `"off"` = kein Popup (Standard; der Cockpit-Bildschirm funktioniert trotzdem), `"auto"` = Popup einschalten (empfohlen), `"d3d11"` (ins Spielbild zeichnen), `"window"` (transparentes Fenster über dem Spiel) |
| `position` | `"top-center"` | `top-left`, `top-center`, `top-right`, `bottom-left`, `bottom-center`, `bottom-right` |
| `offsetX`, `offsetY` | `0`, `0.07` | Abstand vom Bildschirmrand als Anteil der Bildschirmhöhe (0.07 = 7 %) |
| `scale` | `1.0` | Größe; passt sich zusätzlich automatisch an die Auflösung an |
| `durationSeconds` | `6` | Wie lange das Panel sichtbar bleibt |
| `alwaysVisible` | `false` | Panel dauerhaft anzeigen |
| `showLogos` | `true` | Senderlogos anzeigen (aus = es werden auch keine Logos heruntergeladen) |
| `logoCacheMB` | `30` | Höchstgröße des Ordners `logos` (Senderlogos und USB-Cover) in MB, 5–500. Darüber werden die am längsten nicht benutzten Logos gelöscht |
| `urlPrefix` | `"https://radio.scufystudio.de/logo/"` | Woher fehlende Logos geladen werden. Geladene Logos bleiben in `realistic-radio\logos\` und werden nie erneut geladen. Leer = nur Logos, die schon in diesem Ordner liegen, kein Netzzugriff |
| `textNowPlaying`, `textVolume`, `textStopped`, `textMuted`, `textFavourite`, `textConnecting`, `textUnavailable`, `textPowerOff`, `textRadio`, `textStations` | deutsche Texte | Alle Texte im Overlay und auf dem Navi, frei änderbar (`textRadio` = Beschriftung des Quellen-Schilds, `textStations` = „Sender“ in „Sender 3 / 12“) |

#### Autoradio-Display (`"style": "radio"`)

Statt des Panels erscheint über dem Armaturenbrett ein schmales Punktmatrix-Display wie bei einem echten Autoradio: Sendername in Großbuchstaben, Laufschrift bei langen Namen und eine Empfangsanzeige. Lautstärke, Stumm und andere Meldungen erscheinen auf demselben Display. Einstellungen unter `"overlay": { "radio": { … } }`:

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `position` | `"bottom-center"` | Gleiche Werte wie bei der Panel-Position |
| `offsetX`, `offsetY` | `0`, `0.20` | Abstand vom Bildschirmrand als Anteil der Bildschirmhöhe |
| `scale` | `1.0` | Größe |
| `columns` | `16` | Zeichen auf dem Display (8–40) |
| `color` | `"amber"` | `amber`, `green`, `blue`, `white`, `red`, `orange` oder `#RRGGBB` |
| `scrollSeconds` | `0.3` | Tempo der Laufschrift: Sekunden pro Zeichen |

Die Punktmatrix-Zeichen nutzen die klassische 5×7-Schrift der Adafruit GFX Library (BSD-Lizenz, siehe `NOTICE.md`); fehlende Buchstaben werden als Grundbuchstabe gezeigt (À → A), andere Schriften wie Kyrillisch zeichnet eine Windows-Schrift.

### Anzeige auf dem Cockpit-Bildschirm (`"screen": { … }`, experimentell)

Zeigt den Senderwechsel (Logo, Name, Land, Empfang) oder einen Lautstärkebalken mit Prozentzahl für ein paar Sekunden **auf dem Infotainment-/Navi-Bildschirm des LKW**; danach ist die Navigation wieder zu sehen. Ein weiteres Plugin ist nicht nötig: Das Spiel zeichnet jeden Cockpit-Bildschirm in eine eigene Zeichenfläche (Render Target), und sobald das Spiel mit der passenden fertig ist, zeichnet das Plugin seine Anzeige darüber.

**Radio-Seite:** Mit der Taste `screenPage` (Standard **Einfg**) bleibt die Anzeige dauerhaft auf dem Bildschirm, statt nach ein paar Sekunden zu verschwinden: eine eigene Radio-Seite mit Sender bzw. USB-Titel, die sich laufend aktualisiert. Noch einmal drücken holt die Navigation zurück. Die Menüs des Spiels selbst werden dabei nicht umgeschaltet (das SDK bietet dafür keine Schnittstelle); die Radio-Seite liegt im eingestellten Bereich über der Navigation.

Weil jeder LKW und jede Mod andere Zeichenflächen nutzt, muss die richtige einmal gefunden werden:

1. `"enabled": true` und `"probe": true` setzen, Spiel starten und ins Cockpit setzen (Navigation sichtbar).
2. Nach etwa 20 s markiert das Plugin einen Kandidaten nach dem anderen mit einem magentafarbenen Schachbrett und einer Beschriftung wie `3/7  1024x600  f28` (alle 5 s, steht auch im Log).
3. Erscheint das Muster auf dem gewünschten Bildschirm: Breite, Höhe und Format notieren, dann `"probe": false` und `"width"`, `"height"`, `"format"` entsprechend setzen.
4. Steht die Schrift auf dem Kopf: `"flipY": true`. Enthält die Bildschirmtextur mehrere Bildschirme, den Bereich mit `areaX`, `areaY`, `areaW`, `areaH` (Anteile 0–1) eingrenzen.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `enabled` | `true` | Anzeige auf dem Cockpit-Bildschirm einschalten |
| `width`, `height`, `format` | `1024`, `1024`, `29` | Zeichenfläche, in die gezeichnet wird (aus dem Suchmodus; Standard = Navi-Bildschirm des MAN TGX) |
| `probe` | `false` | Suchmodus mit Testbildern |
| `probeSeconds` | `5` | Zeit pro Kandidat im Suchmodus |
| `durationSeconds` | `4` | Wie lange die Anzeige bleibt, bevor die Navigation zurückkommt |
| `areaX`, `areaY`, `areaW`, `areaH` | `0.1, 0.3, 0.8, 0.4` | Bereich der Zeichenfläche, der überdeckt wird |
| `flipY` | `false` | Anzeige umdrehen – nötig bei Zeichenfläche 2 (`target` 2), nicht bei Fläche 1. Wählt man die Zeichenfläche im Einstellungsmenü, wird es passend gesetzt |
| `flipX` | `false` | Waagerecht spiegeln (`flipX` + `flipY` = um 180° gedreht) |
| `grid` | `false` | Testmodus (am einfachsten im Einstellungsmenü): ein 10×10-Koordinatengitter über der ganzen Zeichenfläche und ein orangefarbener Rahmen, der zeigt, wohin die Anzeige gezeichnet wird, mit den Werten in den Ecken. Den Rahmen mit den Bereichs-Reglern verschieben, bis er ganz im sichtbaren Teil des Bildschirms liegt. Wird nie als „an“ gespeichert |
| `design` | `"modern"` | Aussehen der Anzeige: `"modern"` (dunkel, Bernstein), `"ocean"` (Marineblau, Hellblau), `"sport"` (Schwarz, Rot), `"light"` (Weiß, Blau), `"retro"` (grüner LCD-Look), `"classic"` (altes LKW-Radio mit LCD und Stationstasten), `"smart"` (modernes Dashboard mit Symbolleiste), `"presets"` (Senderliste: die Stationstasten als Logo-Kacheln), `"style:<Dateiname>"` (eigener Style aus dem Ordner `styles`, siehe [Eigene Styles](#eigene-styles-styles)) |
| `dimWithLights` | `true` | Mit eingeschaltetem Licht (Standlicht oder Abblendlicht) dimmt die Anzeige mit der Helligkeit des Armaturenbretts, wie ein echter Bildschirm nachts (Beta). Einstellungsmenü → Navi-Bildschirm → **Dimmt mit dem Licht (Beta)** |
| `volumeStyle` | `"card"` | Wie die Lautstärke auf dem Navi erscheint: `"card"` = große Karte, `"bar"` = schmale Leiste oben wie bei modernen Infotainment-Systemen („20%“ und eine dünne Pegellinie; die Navigation bleibt sichtbar). Einstellungsmenü → Navi-Bildschirm → **Lautstärke-Anzeige** |
| `startLogo` | `true` | Startbildschirm beim Einschalten der Zündung (auch bei ausgeschaltetem Radio): Das Logo des Herstellers wird auf Schwarz eingeblendet, wie bei modernen Infotainment-Systemen. Die Logos kommen aus `realistic-radio\truck-logos\` (mitgeliefert für DAF, Iveco, MAN, Mercedes-Benz, Scania, Volvo) (siehe [Truck-Logos](#truck-logos-startbildschirm)); ohne Bild werden Herstellername und Modell gezeigt |
| `startLogoFile` | `""` | Gezeigtes Bild, relativ zu `truck-logos\` (z. B. `"mercedes\\gold.png"`); `""` = das erste Bild für den LKW, `"text"` = nur der Name. Wird im LKW-Preset gespeichert (`"logo"`) – am einfachsten im Einstellungsmenü, Seite LKW |
| `startLogoScale` | `0.55` | Höhe des Start-Logos als Anteil des Anzeigebereichs (0,2–1) |
| `target` | `1` | Manche LKW zeichnen pro Bild mehrere Flächen in der Größe des Bildschirms (z. B. Navi und Kombiinstrument), dann konnte die Anzeige doppelt erscheinen. `1` = nur in die erste zeichnen, `2` = in die zweite, … `0` = in alle (Verhalten bis 1.3). Am einfachsten im Einstellungsmenü bei eingeschaltetem Testmodus; wird je LKW im Preset gespeichert |
| `scale` | `1.0` | Größe von Schrift und Bildern der Anzeige (0,6–1,6). Der Inhalt wird nie höher als der Bereich; ist er niedriger, wird er mittig gesetzt |
| `logoSize` | `1.0` | Größe der Kachel mit Senderlogo / Cover (0,5–1,3) |
| `startLogoSeconds` | `3.5` | Wie lange der Startbildschirm zu sehen ist (1,5–10 s) |

Beispiel (MAN TGX, ETS2 1.61, Navi-Bildschirm): `"width": 1024, "height": 1024, "format": 29, "flipY": false, "target": 1, "areaX": 0.11, "areaY": 0.24, "areaW": 0.78, "areaH": 0.58`. Andere LKW nutzen andere Zeichenflächen.

Unabhängig vom Popup-Overlay, das standardmäßig aus ist (`"overlay": { "mode": "auto" }` schaltet es zusätzlich ein). Dieser Modus hängt sich in die Direct3D-11-Ausgabe des Spiels; im Suchmodus kann das Testbild kurz auch auf anderen Flächen auftauchen. Unverträglichkeiten mit anderen Grafik-Mods sind möglich.

### Eigene Styles (`styles\`)

Jede JSON-Datei im Ordner `realistic-radio\styles\` ist ein eigener Style und erscheint im Einstellungsmenü unter **Navi-Bildschirm → Design** mit „(eigener Style)“. Das Plugin legt dort eine kommentierte Vorlage ab: `_vorlage-template.json`. Kopieren, der Kopie einen Namen ohne `_` am Anfang geben (z. B. `nachtblau.json`), anpassen und im Menü wählen. Dateien mit `_` am Anfang werden nicht aufgelistet. Änderungen an einer Datei sind nach ein paar Sekunden auf dem Bildschirm zu sehen; Fehler stehen im Log (`Styles: …`).

| Schlüssel | Bedeutung |
|---|---|
| `name` | Name im Menü (sonst der Dateiname) |
| `layout` | `"standard"` (Logo links, Text rechts), `"classic"` (altes LKW-Radio), `"smart"` (Dashboard mit Symbolleiste), `"presets"` (Senderliste mit den Stationstasten) |
| `basedOn` | Eingebautes Design, dessen Farben der Ausgangspunkt sind: `modern`, `ocean`, `sport`, `light`, `retro`, `classic`, `smart`, `presets` |
| `font` | Jede in Windows installierte Schrift, z. B. `"Segoe UI"`, `"Bahnschrift"`, `"Consolas"` |
| `glow` | Leuchten in der Akzentfarbe, `0` … `1` |
| `colors` | Nur die Farben, die sich ändern sollen, als `"#RRGGBB"`: `background`, `backgroundBottom` (Verlauf), `accent`, `onAccent` (Schrift auf der Akzentfarbe), `text`, `subtext`, `muted`, `tile` (Flächen und Tasten), `logoTile` (hinter Senderlogos), `inactive` (leere Balken), `icon`, und für `classic` `lcd`, `lcdGlow`, `lcdText` |
| `backgroundImage` | Bild im Ordner `styles` (PNG, JPG, BMP), das die Anzeige hinter allem ausfüllt; `backgroundOpacity` `0` … `1` |

Gespeichert wird das Design als `"design": "style:<Dateiname>"` (auch in den LKW-Presets). Fehlt die Datei, zeigt die Anzeige *Modern*.

### Virtuelles Handy (`"phone": { … }`)

> **Wichtig: Spiel nicht beenden, solange Handy, Einstellungsmenü oder die Scufy-OS-Steuerung offen sind.** In dieser Zeit hält Realistic Radio Maus und Tastatur vom Spiel fern. Bleibt das Spiel beim Beenden hängen (z. B. wegen eines anderen Plugins), kann Windows sonst kurz nicht mehr auf Maus und Tastatur reagieren. Also erst Handy / Menü schließen bzw. die Steuerung mit **Strg + Einfg** beenden, dann das Spiel verlassen. Ab 1.8.0 gibt das Radio Maus und Tastatur von selbst frei, wenn das Spiel geschlossen wird oder nicht mehr reagiert. Und **Strg + Alt + Entf** geht immer.

Nach dem Start des Radios erscheint oben auf dem Navi die Benachrichtigung „Verbunden“ mit dem Namen des Handys. Läuft die Lieferzeit des aktuellen Auftrags bald ab, schreibt der Kunde eine Nachricht. Beides sieht aus wie eine Benachrichtigung auf dem Smartphone (Banner oben, die Navigation bzw. die Radio-Seite bleibt darunter sichtbar) und kommt mit einem kurzen Hinweiston; ist das Popup-Overlay an, erscheint es auch dort. Wann sich der Kunde meldet, wird aus der Telemetrie berechnet (Ende der Lieferzeit minus Spielzeit), einmal pro Auftrag.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `enabled` | `false` | Virtuelles Handy an |
| `name` | `"Phone"` | Name des Handys in der Meldung „Verbunden“ |
| `sound` | `true` | Kurzer Hinweiston (eigene Lautstärke, auch bei stummem Radio) |
| `messages` | `true` | Nachricht vom Kunden, wenn die Lieferzeit knapp wird |
| `minutes` | `60` | Spielminuten vor Ende der Lieferzeit |
| `sender` | `"Kunde"` | Absender der Nachricht |
| `text` | `"Wo bleibt die Lieferung? Wir erwarten {cargo} bald in {city}."` | Nachricht; `{city}`, `{company}`, `{cargo}` und `{time}` (Restzeit) werden ersetzt |

**Das Handy (Umschalt + Einfg):** Unten rechts im Bild erscheint ein Smartphone; solange es offen ist, bedienen Maus und Tastatur das Handy (das Spiel wartet). Esc oder die Handy-Taste schließt es.

| App | Was sie zeigt |
|---|---|
| Nachrichten | Unterhaltungen: der Kunde, die Disposition, die Polizei (Bußgelder) und die Mailbox nicht angenommener Anrufe |
| Telefon | Anrufliste (verpasste in Rot); ein Anruf zeigt, was gesagt wurde, und lässt sich nochmal anhören |
| Auftrag | Fracht, von → nach mit Firmen, Restzeit (rot, wenn zu spät), Entfernung, Ankunftszeit und Lohn, dazu eine kleine Karte mit den Städten ringsum, deinem LKW als Pfeil und dem Ziel |
| Musik | Die Musikordner, die auf **Bluetooth** stehen (Einstellungsmenü → USB / CD): Ordner wählen, Wiedergabe / Pause, nächster / vorheriger Titel |

**Anrufe:** Nimmst du einen neuen Auftrag an und nach einer Lieferung ruft die Disposition an: Das Handy klingelt (auch bei ausgeschaltetem Radio), auf dem Navi steht „Eingehender Anruf“, Handy-Taste drücken und annehmen (Enter oder Klick). Eine Windows-Stimme liest den Text vor, klingt dabei wie am Telefon; ohne Stimme erscheint er als Text. Nicht angenommen nach 25 s: verpasster Anruf, der Text landet auf der Mailbox. Tasten im Handy: ↑ ↓ wählen, Enter öffnen / annehmen, Rücktaste zurück / ablehnen, 1–4 öffnen eine App, Rechtsklick zurück.

| Schlüssel in `"phone"` | Standard | Bedeutung |
|---|---|---|
| `calls` | `true` | Die Disposition ruft bei einem neuen Auftrag und nach der Lieferung an |
| `dispatcher` | `"Disposition"` | Name des Anrufers |
| `voice` | `true` | Eine Windows-Stimme spricht die Anrufe (deutsche bzw. englische Stimme bevorzugt, sonst die Standardstimme von Windows) |
| `fines` | `true` | Eine Nachricht von der Polizei bei jedem Bußgeld (Grund und Betrag) |

Nachrichten und Anrufe werden in `realistic-radio\phone-ets2.json` (`phone-ats.json`) gespeichert.

Die Handy-Einstellungen gehören zu den Navi-Einstellungen und werden deshalb **je LKW-Preset** gespeichert: Wechselst du in einen LKW mit eigenem Preset, werden dessen Handy-Einstellungen geladen (Log: `Phone: …`).

**Add-ons – weitere Apps im Handy:** Zusatz-Plugins bringen eigene Apps auf den Startbildschirm, z. B. **Aufträge+** (`realistic-radio-jobs.dll`: eigene Aufträge, nur Einzelspieler), **Bus+** (`realistic-radio-bus.dll`: Fahrplan und eigene Buslinien), **Live** (`realistic-radio-live.dll`: Aufträge und Linien direkt ins laufende Spiel, ohne F5/F9) und **Web-App** (`realistic-radio-webapp.dll`: Spotify im Handy über WebView2). Die DLLs kommen einfach neben `realistic-radio.dll` in den `plugins`-Ordner. Eigene Add-ons bauen: siehe `sdk/addon/README.md`.

### LKW-Presets (`"presets"`, `"activePreset"`, `"presetAuto"`)

Jeder LKW hat einen anderen Bildschirm – der Bereich, der im MAN passt, kann im Scania abgeschnitten sein. Presets speichern die Navi-Einstellungen pro LKW.

**Standard-Presets** sind für MAN TGX, Scania R und S, Mercedes-Benz New Actros, DAF NGD und Iveco S-Way dabei – diese LKW brauchen keine Einrichtung. Scania R und S haben dasselbe Cockpit: Standard ist der normale Bildschirm; für einen Scania mit **Smart Dashboard** das Preset **Scania R/S Smart Dashboard** wählen (Seite LKW → Laden oder mit dem LKW verknüpfen). Ändert man ein Standard-Preset, wird daraus ein eigenes Preset mit demselben Namen (markiert als *angepasst*); löscht man es, gelten wieder die Standardwerte. Standard-Presets werden nicht in die Datei geschrieben.

Für weitere LKW legt man einmal ein Preset im Einstellungsmenü an, Seite **LKW**:

1. In den LKW steigen, die Anzeige auf der Seite **Navi-Bildschirm** einstellen (Testmodus, Regler, Design).
2. Auf der Seite **LKW** auf **Neues Preset** klicken. Das Preset bekommt den Namen des LKWs und wird über die LKW-ID aus der Telemetrie (z. B. `vehicle.scania.s_2016`) mit ihm verknüpft.
3. In den anderen LKW wiederholen. Mit **Automatisch je LKW wechseln** (standardmäßig an) wird das passende Preset geladen, sobald man in einen LKW steigt.

Änderungen auf der Seite **Navi-Bildschirm** landen sofort im aktiven Preset. **Aktives Preset** / **Laden** wählt ein Preset von Hand, **Mit diesem LKW verknüpfen** / **Verknüpfung lösen** ändern die Verknüpfung, **Aktives Preset löschen** entfernt ein eigenes Preset (zweimal klicken; die Navi-Werte bleiben). Ein LKW ohne Preset behält die aktuellen Navi-Einstellungen und verändert die Presets anderer LKW nicht.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `presets` | `[]` | Liste der Presets: `{ "name": "Scania S", "trucks": ["vehicle.scania.s_2016"], "screen": { "width", "height", "format", "areaX", "areaY", "areaW", "areaH", "flipX", "flipY", "design", "durationSeconds" } }` |
| `activePreset` | `""` | Name des aktiven Presets (`""` = keins) |
| `presetAuto` | `true` | Beim Einsteigen automatisch das Preset des LKWs laden |

### Truck-Logos (Startbildschirm)

Beim Einschalten der Zündung zeigt das Navi ein paar Sekunden das Logo des Herstellers. Logos für **DAF, Iveco, MAN, Mercedes-Benz (8 Farben), Scania und Volvo** liefert das Plugin mit: Sie stecken in der DLL und werden beim ersten Start in `realistic-radio\truck-logos\` abgelegt (jedes nur einmal – gelöschte oder ersetzte Logos bleiben so, siehe `delivered-logos.txt`). Für Renault, Mod-LKW oder andere Bilder legst du eigene in denselben Ordner. Den Ordner legt das Plugin selbst an, mit einem Unterordner für jeden Hersteller im Spiel und – sobald du einen fährst – für jede Mod-Marke; du musst die Bilder also nur hineinlegen. Einstellungsmenü → LKW → **Logo-Ordner** öffnet den Ordner des LKWs, in dem du sitzt:

- ein Ordner pro Hersteller-ID: `man\`, `scania\`, `volvo\`, `daf\`, `mercedes\`, `iveco\`, `renault\` – mit beliebig vielen Bildern (PNG, JPG, BMP), z. B. `mercedes\gold.png`, `mercedes\silber.png`
- oder Dateien direkt in `truck-logos\`: `scania.png`, `scania-neon.png`
- **Mod-LKW:** ein Ordner mit der Hersteller-ID des Mods oder mit seiner LKW-ID (gilt dann nur für dieses Modell). Beide stehen im `realistic-radio.log` in der Zeile `Start logo: …`.

Handy-Hintergrundbilder und Fotos gehen direkt: Ein dunkler Hintergrund wird automatisch durchsichtig und das Bild auf das Logo zugeschnitten. Gibt es mehrere Bilder, wählst du im Einstellungsmenü → **LKW** → **Start-Logo** eins aus (automatisch / nur Name / eins der Bilder); die Wahl wird im aktiven LKW-Preset gespeichert, so kann jeder LKW sein eigenes haben. **Vorschau auf dem Navi** zeigt es sofort.

### Radio-Speicher je LKW (`"truckMemory"`)

Einstellungsmenü → **LKW** → **Radio-Speicher je LKW** (standardmäßig aus): Dann hat jeder LKW sein eigenes Radio wie in echt. Er merkt sich den zuletzt gehörten Sender in jedem Land, eigene Favoriten (**Pause**), Lautstärke und Stumm, die Quelle (Radio oder welcher USB / welche CD) und den Titel auf jedem USB / jeder CD. Steigt man in einen anderen LKW, macht dessen Radio dort weiter, wo man es verlassen hat; ein LKW, den man zum ersten Mal fährt, übernimmt die aktuellen Radio-Einstellungen. Die LKW werden über die LKW-ID aus der Telemetrie unterschieden. Gespeichert wird in `realistic-radio\trucks-ets2.json` (in ATS `trucks-ats.json`); Länder ohne LKW-Favorit nutzen weiter die allgemeinen Favoriten.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `truckMemory` | `false` | Radio-Speicher je LKW an / aus |

### USB / CD (`"media": { … }`)

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `enabled` | `true` | USB/CD-Modus erlauben. `false` = die Taste `source` tut nichts |
| `folder` | `"usb"` | Musikordner: relativ zum Ordner `realistic-radio` oder ein vollständiger Pfad, z. B. `"D:\\Musik\\Truck"` (in JSON doppelte Backslashes oder `/`) |
| `folderPerDisc` | `true` | Jeder Unterordner des Musikordners ist ein eigener USB / eine eigene CD. `false` = der ganze Ordner ist ein USB (wie in 1.1.0) |
| `label` | `"USB"` | Standard-Typ für Ordner ohne eigenen Typ: `"USB"`, `"CD"`, `"SD"`, `"Kassette"`, `"Bluetooth"`, `"AUX"` oder ein eigener Text. Bei mehreren gleichen wird die Nummer angehängt (`USB 2`) |
| `types` | `{}` | Typ je Musikordner, z. B. `{ "Rock Music": "cd", "Rap Music": "cassette" }` (`usb`, `cd`, `sd`, `cassette`, `bluetooth`, `aux`); am einfachsten im Einstellungsmenü |
| `shuffle` | `false` | Zufallswiedergabe (neue Reihenfolge bei jedem Umschalten auf USB) |
| `repeat` | `"all"` | `"all"` = nach dem letzten Titel von vorn, `"one"` = Titel wiederholen, `"off"` = nach dem letzten Titel anhalten |
| `textTrack`, `textPaused`, `textEmpty` | `"Titel"`, `"Pause"`, `"Kein Medientyp erkannt"` | Texte auf dem Navi |

### Anzeige auf dem LKW-Bildschirm (`"display": { … }`, optional)

Das Plugin kann ein natives Fenster „Realistic Radio Display“ öffnen, das das Radio als Infotainment-Bildschirm zeigt. Das separate Plugin [PrismTextureStreamer](https://github.com/Baldywaldy09/PrismTextureStreamer) (nicht Teil dieses Projekts) kann dieses Fenster auf den GPS- oder Dashboard-Bildschirm im LKW spiegeln. Standardmäßig ist es aus.

| Schlüssel | Standard | Bedeutung |
|---|---|---|
| `enabled` | `false` | Display-Fenster öffnen |
| `width`, `height` | `1280`, `720` | Größe in Pixeln |
| `offscreen` | `true` | Fenster außerhalb des sichtbaren Desktops platzieren. Bleibt es in PrismTextureStreamer schwarz, auf `false` setzen |
| `title` | `"Realistic Radio Display"` | Fenstertitel |

## USB / CD: eigene Musik

1. Musikdateien in den Ordner `plugins\realistic-radio\usb\` kopieren. Er wird beim ersten Start automatisch angelegt (mit einer kurzen `LIES-MICH - READ-ME.txt`).
2. **Jeder Ordner darin ist ein eigener USB-Stick / eine eigene CD**, benannt nach dem Ordner:
   ```
   usb\
   ├── Privat Music\        → USB 1
   ├── Rock Music\          → USB 2
   │   ├── Album A\         (gehört zu USB 2)
   │   └── Album B\         (gehört zu USB 2)
   ├── Rap Music\           → USB 3
   └── YouTube Playlist\    → USB 4
   ```
   Dateien, die direkt in `usb\` liegen, bilden einen weiteren USB (dann ist das USB 1). Leere Ordner werden übersprungen.
3. Im Spiel **Pos1** drücken: Das Radio verstummt, und USB 1 startet beim zuletzt dort gespielten Titel. Jedes weitere **Pos1** schaltet zum nächsten USB, nach dem letzten zurück zum Radio, auf den zuletzt gehörten Sender. Wer direkt zwischen den USB wechseln möchte, belegt `keys.nextDisc` und `keys.previousDisc`.
4. Der Ordner wird beim Umschalten vom Radio auf USB neu eingelesen; neue Dateien und Ordner kann man also auch während des Spiels hinzufügen.

Soll der ganze Ordner wie in Version 1.1.0 ein einziger USB sein (Unterordner = Alben), `"media": { "folderPerDisc": false }` setzen.

| Taste im USB/CD-Modus | Wirkung |
|---|---|
| → (Pfeil rechts) | Nächster Titel |
| ← (Pfeil links) | Zurück zum Anfang des Titels; innerhalb der ersten 3 Sekunden zum vorherigen Titel (wie beim CD-Spieler) |
| Ende | Pause / weiter (die Stelle bleibt erhalten) |
| ↑ / ↓, Stumm | Lautstärke wie beim Radio |
| Pause (Favorit) | ohne Funktion, Favoriten gibt es nur für Sender |

- **Formate:** MP3, WAV und FLAC spielt das Plugin selbst; M4A, AAC und WMA über Windows Media Foundation (bei Windows 10/11 dabei; bei „N“-Editionen ohne Media Feature Pack nicht).
- **Reihenfolge:** USB und Titel wie im Windows-Explorer nach Namen sortiert („2“ vor „10“), innerhalb eines USB zuerst die Dateien eines Ordners, dann seine Unterordner. Bis zu 5.000 Dateien insgesamt, 8 Ordnerebenen.
- **Fortsetzen:** Jeder USB merkt sich seinen letzten Titel. Beim Spielstart geht es mit der zuletzt gewählten Quelle weiter.
- **Anzeige:** Titel, Interpret und Album kommen aus den ID3-Tags von MP3-Dateien. Andere Formate und MP3 ohne Tags nutzen den Dateinamen: `Interpret - Titel.mp3` (eine führende Titelnummer wie `01 - ` wird entfernt), als Album gilt der Ordnername.
- **Cover:** ein in der MP3 eingebettetes Bild oder eine `cover.jpg`, `folder.jpg` oder `front.jpg` (auch `.png`) im Ordner des Titels. Eingebettete Cover werden einmal nach `realistic-radio\logos\` geschrieben. Ohne Cover zeigt das Navi ein Bild passend zum Typ des Ordners (CD, USB-Stick, SD-Karte, Kassette, Bluetooth, Klinkenstecker).
- **Typ pro Ordner:** Im Einstellungsmenü (Seite USB / CD) lässt sich jeder Musikordner als USB, CD, SD-Karte, Kassette, Bluetooth oder AUX festlegen; der Knopf **Öffnen** dort öffnet den Musikordner im Explorer.
- Bei Zündung aus wird der Titel angehalten und läuft beim Einschalten an derselben Stelle weiter. Nach dem Umschalten oder dem Spielstart beginnt der gemerkte Titel von vorn.
- Im USB-Modus gibt es kein Rauschen und keinen automatischen Senderwechsel; der Empfang wird im Hintergrund weiter berechnet, sodass beim Zurückschalten sofort der passende Sender kommt.

## Eigene Sender hinzufügen

Kopiere `realistic-radio\custom-stations-ets2.example.json` im selben Ordner nach `custom-stations-ets2.json` und trage dort deine Sender ein. Updates enthalten nie eine `custom-stations-ets2.json`, deine Datei wird also nie überschrieben.

```jsonc
{
  // Schlüssel = Region aus ets2.json, z. B. "germany" (bundesweit), "germany-bw", "germany-br",
  // "austria", "netherlands", "uk", "france", ...
  "germany": [
    {
      "name": "Radio Bollerwagen",
      "url": "https://stream.ffn.de/radiobollerwagen/mp3-192",
      "logo": "stations/images-europe/germany-nds/Radio Bollerwagen.png"
    }
  ]
}
```

- Ein Sender mit **gleichem Namen** wie ein vorhandener in dieser Region ersetzt ihn (z. B. um eine kaputte Stream-URL zu korrigieren).
- Ein Sender mit **neuem Namen** wird ans Ende der Liste dieser Region angehängt.
- `logo` ist optional: eine vollständige `https://`-Adresse eines Bildes (PNG oder JPG) oder ein Dateiname. Ein Dateiname wird zuerst in `realistic-radio\logos\` gesucht und sonst von `urlPrefix` geladen.
- `url` kann auch eine lokale Audiodatei sein. Ein relativer Pfad wird im Ordner `realistic-radio` gesucht.
- `frequency` ist optional: die UKW-Frequenz für das Frequenz-Radio, z. B. `"frequency": 94.7` (auch zum Korrigieren der Frequenz eines vorhandenen Senders: gleicher Name, gleiche Region).

Die Regionsnamen findest du in `ets2.json` unter `"stations"`. Regionen mit Bindestrich sind Teilgebiete, z. B. `germany-swr` oder `germany-muenchen`. In Grenznähe empfängst du oft mehrere Regionen gleichzeitig.

## Sprachen

Menüs, Popup, Navi und Handy gibt es auf **Deutsch**, **Englisch** und **Russisch** (Einstellungsmenü → Radio → Sprache des Menüs, Einstellung `"menuLanguage"`). Weitere Sprachen kann jeder selbst hinzufügen – ohne das Plugin neu zu bauen:

1. Spiel einmal mit 1.7.0 oder neuer starten. Im Ordner `realistic-radio\languages\` liegt dann **`_Vorlage - template.txt`** mit allen Texten des Plugins (jeweils Deutsch und Englisch).
2. Die Vorlage kopieren und umbenennen, z. B. in **`pl.txt`** (ohne `_` am Anfang).
3. Oben `CODE` (Kürzel, z. B. `pl`) und `NAME` (so erscheint die Sprache im Menü, z. B. `Polski`) eintragen, dann hinter jedes `TEXT:` die Übersetzung schreiben:
   ```
   CODE: pl
   NAME: Polski
   VOICE: 415
   DECIMAL: ,
   THOUSANDS: space

   [1]
   DE: Lautstärke
   EN: Volume
   TEXT: Głośność
   ```
4. Spiel neu starten → Einstellungsmenü → Radio → Sprache des Menüs → **Polski**. Ist die Übersetzung noch nicht fertig, steht der Anteil dahinter, z. B. „Polski (35 %)“.

Hinweise:
- Leer gelassene Texte erscheinen auf Englisch. Platzhalter wie `{city}`, `{n}`, `{station}`, `{time}` und Zeichen wie `•` `→` `–` unverändert übernehmen; die Reihenfolge der Wörter darf sich ändern.
- `VOICE` (optional): Windows-Sprach-ID der Stimme für die Anrufe der Disposition, z. B. `415` Polnisch, `40C` Französisch, `410` Italienisch, `413` Niederländisch, `405` Tschechisch, `40A` Spanisch, `41F` Türkisch. Ohne Angabe (oder ohne passende Windows-Stimme) spricht die Standardstimme.
- `DECIMAL` / `THOUSANDS`: Dezimal- und Tausendertrennzeichen (`94,3 MHz`, `12.500 €`); `space` = Leerzeichen, `none` = keins.
- Die Datei muss UTF-8 sein (Editor von Windows: „Speichern unter“ → Codierung UTF-8).
- Kommen mit einem Update neue Texte dazu, hängt das Plugin sie unten an deine Datei an (leer). Die Vorlage selbst wird bei jedem Start neu geschrieben – also nicht in der Vorlage übersetzen.
- `_Beispiel Russisch - example Russian.txt` zeigt eine fertige Übersetzung. Als `ru.txt` kopiert, ersetzen deren Texte die eingebauten – so lässt sich die russische Übersetzung verbessern.
- Log: `Languages: pl 'Polski' from pl.txt - 152 of 440 texts translated`.
- **Fertige Übersetzungen gern an mich schicken** (SCS-Forum oder GitHub) – dann kommen sie für alle ins Plugin.

## Fehlersuche

Fast jedes Problem lässt sich an `realistic-radio\realistic-radio.log` erkennen. Wenn du um Hilfe bittest, häng diese Datei immer an.

| Problem | Ursache und Lösung |
|---|---|
| Kein Ton mit **Ton ausgeben → Kabine des Spiels** | Die **Radio-Lautstärke** des Spiels (Optionen → Audio) gilt in der Kabine auch für Realistic Radio – hochdrehen. Im Log steht, ob die Kabine genutzt wird: `Game audio: the radio plays in the cab`; steht dort `not possible` oder `cannot …`, bleibt der Ton auf dem Windows-Gerät. |
| Außerhalb des LKWs bleibt das Radio so laut wie drinnen | Einstellungsmenü → Radio → **Leiser außerhalb des LKWs** einschalten; der Hinweis darunter zeigt, was das Plugin sieht. Im Log stehen `Outside: left the cab` und alle 5 s die Entfernung – diese Zeilen (und die mit `Game audio:`) bitte schicken. |
| Das Radio des Spiels spielt gleichzeitig | Einstellungsmenü → Radio → **Spielradio stummschalten** einschalten. Log: `Game audio: the game's own radio is muted while Realistic Radio plays`. |
| Menü unsichtbar oder Radioanzeige auf dem Navi fehlt mit Snowymoon, ReShade oder anderen Grafik-Tools | Realistic Radio zeichnet erst nach den Effekten des Tools (Log: `graphics tool detected`). Ruft das Tool die Bildausgabe von Windows direkt auf (Snowymoon), wechselt Realistic Radio nach 5 s auf Code-Hooks (Log: `code hooks on Present … are on`) – ab 1.4.7. Ein Menü, das nicht gezeichnet werden kann, schließt sich nach 2,5 s wieder. Nutzt das Tool **Ende** für sein eigenes Menü, die Stopp-Taste von Realistic Radio (`keys.stop`) auf eine andere Taste legen. Klappt es trotzdem nicht: Log schicken (Zeilen mit `Overlay:`). |
| Es wird keine `realistic-radio.log` angelegt | Die DLL wurde nicht geladen. Ordner prüfen: Er muss `bin\win_x64\plugins\` heißen. Wurde die Meldung zu den „erweiterten SDK-Funktionen“ mit OK bestätigt? |
| Radio bei Lautstärke 0 noch hörbar oder zwei Sender gleichzeitig | Das Plugin ist doppelt installiert (z. B. `realistic-radio (1).dll`). Im Log steht dann `WARNING: another radio plugin DLL is in the plugins folder`; nur eine DLL behalten. Eine zweite Kopie dieser Version bleibt von selbst inaktiv. |
| „Data file not found“ im Log | Das Plugin konnte seinen Ordner neben der DLL nicht schreiben (z. B. keine Schreibrechte im Spielordner). Im Log nach „Could not write“ suchen. |
| Kein Ton, Log zeigt `Connected:` | Standard-Audiogerät von Windows prüfen (steht im Log als `Audio device: …`). Zündung an? Stumm geschaltet? |
| „MP3 decoder init failed“ | Der Stream ist kein echtes MP3. URL aus dem Log melden oder über eigene Sender ersetzen. |
| „Media Foundation cannot open …“ | Windows kann dieses Format nicht abspielen (z. B. manche HLS- oder Ogg-Streams). Anderen Sender wählen oder URL ersetzen. |
| Overlay zeigt „Sender nicht erreichbar“ | Der Stream ist gerade nicht erreichbar. Das Plugin versucht es im Hintergrund weiter; meist ist Weiterschalten schneller. |
| Kein Popup-Overlay | Es ist standardmäßig aus: `"overlay": { "mode": "auto" }` setzen. Ist es an, aber nicht sichtbar, im Log nach `Overlay:` suchen; `Present hook installed` und `D3D11 renderer ready` bedeuten, dass es aktiv ist. Bei Konflikten mit einem anderen Overlay-Tool `"mode": "window"` probieren. |
| Overlay verdeckt einen Teil des HUD | `position`, `offsetY` oder `scale` ändern. |
| Kein Senderlogo | Logos werden beim ersten Gebrauch von `radio.scufystudio.de` geladen; ohne Internet oder bei Serverausfall erscheint das Panel ohne Logo, und nach 10 Minuten wird es erneut versucht. |
| Tasten tun nichts | Ist das Spiel das aktive Fenster? Eventuell belegt ein anderes Programm die Taste; eine andere wählen. |
| Stationstaste 7 / 9 tut nichts, das Navi zeigt „NumPad7 → MotionCab“ | MotionCab (Dynamic Head-Motion) oder ein anderes Plugin des SPF Frameworks benutzt die Taste, deshalb lässt das Radio sie in Ruhe. Im Einstellungsmenü eine andere Taste für die Stationstaste wählen oder in MotionCab eine andere Taste. |
| „Kein Medientyp erkannt“ | Im Ordner `realistic-radio\usb\` (oder dem unter `media.folder` eingestellten) liegt keine Datei mit unterstützter Endung. Im Log steht `USB: 0 file(s) in …` mit dem genauen Pfad. |
| Ein USB-Titel wird übersprungen | Die Datei ließ sich nicht abspielen (`Cannot play file:` im Log), z. B. ein kopiergeschütztes WMA. Spielt keine einzige Datei, hält der USB-Modus an. |
| Falscher Titel oder Interpret | Die ID3-Tags der MP3 prüfen (z. B. mit Mp3tag). Bei anderen Formaten den Dateinamen als `Interpret - Titel` benennen. |
| Ein erwarteter Sender fehlt | Er ist der Region, in der du bist, nicht zugeordnet. Du empfängst nur Regionen in Reichweite. Als eigenen Sender ergänzen. |

## Bekannte Einschränkungen

- **Die Anzeige auf dem Cockpit-Bildschirm braucht einen modernen Infotainment-Bildschirm.** Die Standardwerte (ermittelt im MAN TGX, ETS2 1.61) haben in allen bisher getesteten MAN- und Scania-Modellen sowie Mod-LKW funktioniert, alle mit modernem Infotainment-/Navi-Bildschirm. LKW mit altem Radio sind noch nicht getestet; erscheint die Anzeige nicht, Such- und Gittermodus nutzen oder die Anzeige abschalten. Das SCS-Telemetrie-SDK selbst kann nicht auf Cockpit-Bildschirme schreiben; das funktioniert über einen Eingriff in die Direct3D-11-Ausgabe des Spiels.
- **Das spieleigene Radio wird nicht gesteuert.** Das Plugin spielt seinen eigenen Ton über Windows ab.
- **Nicht jeder Stream funktioniert.** Sender-URLs ändern sich mit der Zeit. Manche AAC/HLS-Streams kann Windows Media Foundation nicht öffnen; jede URL lässt sich über eigene Sender ersetzen.
- **Das Overlay hängt sich in die DirectX-11-Ausgabe des Spiels.** Mit dem OpenGL-Renderer weicht das Plugin auf ein transparentes Fenster aus; über exklusivem Vollbild ist das nicht garantiert. Konflikte mit anderen Overlay-Tools (Steam-Overlay, RTSS, ReShade, Multiplayer-Clients) sind möglich.
- **Die DLL bleibt bis zum Spielende geladen**, sobald das Overlay aktiv ist. Das ist Absicht, damit das Spiel nie in entladenen Code springt.
- **USB/CD-Modus:** Tags werden nur aus MP3-Dateien gelesen (ID3v1/ID3v2); kein Vor- oder Zurückspulen innerhalb eines Titels; Ogg/Opus werden nicht unterstützt.
- **3 Sender haben kein Logo** (deren Logos gibt es nur als SVG).
- **American Truck Simulator:** Daten sind enthalten und werden automatisch erkannt, ATS ist aber ungetestet.

## Wie es funktioniert

Alles, was so ein Radio braucht, läuft im Plugin selbst, ohne separates Programm:

| Teil | Umsetzung |
|---|---|
| LKW-Position, Zündung, Motor, Tempo | Direkt aus dem SCS-Telemetrie-SDK (`truck.world.placement`, `truck.electric.enabled`, `truck.engine.enabled`, `truck.speed`) |
| Senderwahl, Empfang, Rauschen | `RadioManager` und `ReceptionCalculator` in C++ |
| Wiedergabe | miniaudio (WASAPI), WinHTTP und Windows Media Foundation |
| Bedienung, Favoriten, Einstellungen | Radio-Thread in der DLL; Einstellungen und Favoriten als JSON-Dateien |
| Anzeige | Eigenes Direct3D-11-Overlay |

```
ETS2 ──scs_telemetry_init──► Plugin.cpp ── speichert nur Position und Zündung (atomar, blockiert nie)
                                 │
                                 ▼
                           Radio-Thread (alle 50 ms)
                           ├─ InputManager        Tastatur / Controller
                           ├─ RadioManager        Senderlogik aus main.js, Quelle Radio/USB
                           │   ├─ StationDatabase, Favoriten, eigene Sender
                           │   ├─ ReceptionCalculator
                           │   └─ MediaLibrary    USB-Ordner, ID3-Tags, Cover
                           ├─ Overlay             Panel-Darstellung, Logo-Zwischenspeicher
                           │   └─ D3D11Overlay    Hook auf IDXGISwapChain::Present
                           ├─ DisplayWindow       optionales Fenster für PrismTextureStreamer
                           └─ AudioEngine         Mischer: Stream + Rauschen + Umschaltgeräusch
                               └─ StreamSession   ein Thread pro Sender oder USB-Titel, 4 s Puffer, Wiederverbindung
```

Grundregeln im Code:

- `DllMain` tut nichts. Threads, Audiogerät und Netzwerk starten erst in `scs_telemetry_init`, wie vom SDK vorgesehen.
- Spiel-Callbacks speichern nur Werte und warten nie auf Ton oder Netzwerk.
- Stream-Threads halten eine Referenz auf die DLL, damit ein langsamer Netzwerkaufruf beim Entladen des Plugins das Spiel nicht abstürzen lässt.
- Das Overlay sichert vor dem Zeichnen den Direct3D-Zustand des Spiels, den es verändert, von Hand und stellt ihn danach wieder her.

## Selbst kompilieren

**Voraussetzungen:** CMake 3.16 oder neuer und entweder Visual Studio 2019/2022 (x64) oder eine MinGW-w64-/llvm-mingw-Toolchain. Alle Bibliotheken liegen im Repository; es muss nichts heruntergeladen werden.

**Visual Studio (Windows):**

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
```

**Cross-Kompilierung unter Linux** (so werden die Release-DLLs gebaut, mit llvm-mingw 20241217):

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=toolchain-mingw.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Ergebnis ist eine einzige `realistic-radio.dll`. Die Dateien aus `data/` (Senderlisten, Sounds, Beispieldatei) werden über `src/resources.rc.in` eingebettet; nach Änderungen an den Senderdaten einfach neu bauen.

**Senderdaten neu erzeugen:** `tools/convert_data.js` wandelt Sender- und Städtelisten aus dem JavaScript-Format, in dem sie veröffentlicht wurden, in das JSON-Format des Plugins um (Node.js wird nur für diesen Schritt gebraucht, nie von Spielern):

```sh
git clone <Repository mit den Senderdaten>
node tools/convert_data.js <Pfad>/web data
```

**Regressionstest der Senderwahl:** `tools/equivalence-test/` lässt eine JavaScript-Referenzimplementierung und den C++-Code nebeneinander an Tausenden Positionen laufen und vergleicht die Ergebnisse.

**Texte und Übersetzungen:** `python3 tools/l10n/make_l10n.py` sammelt alle Texte aus dem Quellcode (Deutsch / Englisch) und erzeugt mit den eingebauten Übersetzungen aus `tools/l10n/ru.txt` die Tabelle `src/L10nTexts.inc`; `--update` trägt neue Texte (leer) in `ru.txt` ein.

### Verwendete Bibliotheken

| Bibliothek | Version | Lizenz | Zweck |
|---|---|---|---|
| [miniaudio](https://github.com/mackron/miniaudio) | 0.11.25 | Public Domain oder MIT-0 | Audioausgabe, MP3-Decoding, Resampling |
| [MinHook](https://github.com/TsudaKageyu/minhook) | git 8af6b4a (Sept. 2026) | BSD 2-Clause | Rückfall-Code-Hooks für Grafik-Tools wie Snowymoon |
| [nlohmann/json](https://github.com/nlohmann/json) | 3.11.3 | MIT | Lesen der JSON-Dateien |
| [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library) (nur 5×7-Schrift) | – | BSD | Punktmatrix-Zeichen des Autoradio-Displays |
| SCS-Telemetrie-SDK | 1.x | MIT-ähnlich, siehe `sdk/sdk_license.txt` | Schnittstelle zum Spiel |
| Windows-Systembibliotheken | – | – | WinHTTP, Media Foundation, Direct3D 11, DXGI, WIC, GDI, WinMM, URLMon; `d3dcompiler_47.dll` zur Laufzeit (Teil von Windows 10/11) |

Die DLL ist statisch gelinkt; ein Visual-C++-Redistributable wird nicht benötigt.

### Logo-Server

Das Plugin lädt das Logo eines Senders von `<urlPrefix><Logo-Pfad>`. Der Logo-Pfad ist der `logo`-Wert aus den Senderdaten, z. B.
`stations/images-europe/germany/80s80s.png` → `https://radio.scufystudio.de/logo/stations/images-europe/germany/80s80s.png`.
Leerzeichen und Sonderzeichen werden URL-kodiert (UTF-8), z. B. `Radio Bollerwagen.png` → `Radio%20Bollerwagen.png`.
Der Ordner `server/logo/` enthält alle Logos (verkleinert auf 200 px) in genau dieser Ordnerstruktur. Geladene Logos werden lokal in `realistic-radio\logos\` gespeichert und nicht erneut geladen.

## Projektstruktur

```
├── CMakeLists.txt             Build-Definition
├── toolchain-mingw.cmake      Toolchain für Cross-Kompilierung
├── src/                       C++-Quellcode des Plugins
│   ├── Plugin.cpp             SDK-Einstiegspunkte, Telemetrie, Radio-Thread
│   ├── RadioManager.*         Senderlogik
│   ├── ReceptionCalculator.*  Reichweite und Empfang
│   ├── StationDatabase.*      Sender, Städte, Favoriten, eigene Sender
│   ├── MediaLibrary.*         USB/CD-Modus: Ordner einlesen, ID3-Tags, Cover
│   ├── AudioEngine.*          Mischer und Audiogerät
│   ├── StreamSource.*         Netzwerk-Streams, Decoding, Wiederverbindung
│   ├── NetReader.h            macht den Anfang eines Live-Streams zurückspulbar
│   ├── Overlay.*, OverlayImage.*, D3D11Overlay.*   Ingame-Overlay
│   ├── CardStyles.*           eigene Styles aus dem Ordner styles
│   ├── GameAudio.*            Ton über das Spiel (Kabine, Spielradio stumm)
│   ├── Phone.*, Speech.*      virtuelles Handy (Apps, Anrufe, Windows-Stimmen)
│   ├── DisplayWindow.*        optionales Display-Fenster
│   ├── InputManager.*         Tastatur und Controller
│   ├── InputBlock.*           hält die Maus vom Spiel fern, solange das Menü offen ist
│   ├── PluginApi.cpp          Zeichen-Schnittstelle für Trucker Chat (rr_…-Exporte)
│   ├── SettingsMenu.*         Einstellungsmenü (Strg + 0)
│   ├── MenuInput.*            Tastatur und Maus fürs Menü (vom Spiel ferngehalten)
│   ├── Config.*, Logger.*     Einstellungen und Log
│   ├── EmbeddedData.*, resources.rc.in   eingebettete Datendateien, beim ersten Start entpackt
│   └── MiniaudioImpl.cpp      Übersetzungseinheit für miniaudio
├── data/                      Sender-/Städtedaten und Sounds (in die DLL eingebettet)
├── server/logo/               Senderlogos für den Logo-Server (radio.scufystudio.de/logo/)
├── sdk/                       Header des SCS-Telemetrie-SDK
├── third_party/               miniaudio, nlohmann/json, 5×7-Schrift (Adafruit GFX), MinHook
└── tools/                     Datenkonverter, Vergleichstest, Texte (l10n)
```

## Lizenz und Danksagung

Realistic Radio © 2026 **ScufyKing**. Lizenziert unter der **Mozilla Public License 2.0** (MPL-2.0), siehe [`LICENSE`](LICENSE).

Die Senderlisten, Städtekoordinaten, das Rausch- und Umschaltgeräusch sowie Teile der Senderwahl-Logik stammen aus Drittquellen unter MPL-2.0. Die Lizenz verlangt, deren Urheberhinweise beizubehalten; sie stehen in [`NOTICE.md`](NOTICE.md), zusammen mit den Hinweisen zu den verwendeten Bibliotheken. Senderlogos und Radiostreams gehören den jeweiligen Sendern.

Dieses Projekt steht in keiner Verbindung zu SCS Software und wird nicht von SCS Software unterstützt. Euro Truck Simulator 2 und American Truck Simulator sind Marken von SCS Software.

**Mitmachen:** Issues und Pull Requests sind willkommen. Bitte hänge bei Fehlermeldungen die `realistic-radio.log` an und melde kaputte Sender-URLs mit Sendername und Region.
