[English](INSTALL.md)

# GabagoolOS auf dem HiBy R1 installieren

Am einfachsten geht es per WLAN, über die
[Installationsseite](https://smallgapsstudio.com/gabagoolos/install/) (auf
Englisch) auf deinem Handy oder Computer. Du brauchst kein Kabel. Die Schritte
stehen unten, und die Seite zeigt zu jedem ein Bild. Dieselbe Seite kann auch
mit dem Kabel installieren, in Chrome oder Edge am Computer.

Es läuft auf R1-Geräten mit HiBy-Firmware 1.6, 2.0 und 2.1.

## Bevor du anfängst

1. Lade den R1 auf mindestens 50 %.
2. Sichere deine SD-Karte.
3. Lade die offizielle R1-Firmware aus dem Hilfecenter von HiBy herunter
   (https://store.hiby.com/apps/help-center) und bewahre sie gut auf. Damit
   kommst du zurück zur Original-Firmware.

## Per WLAN

Im R1 muss eine microSD-Karte mit 500 MB freiem Platz stecken. Hängt der R1 an
einem Computer, zieh ihn zuerst ab.

1. Öffne im HiBy-Player **Wireless** und schalte **Wi-Fi** ein. Verbinde dich
   mit demselben WLAN wie dein Handy oder Computer.
2. Öffne in den Einstellungen des HiBy-Players **Import Music via Wi-Fi**. Der
   R1 zeigt seine Adresse an. Lass diese Seite offen.
3. Tippe die Adresse auf der
   [Installationsseite](https://smallgapsstudio.com/gabagoolos/install/) ein und
   drück **Install**. Die Seite schickt eine einzige Datei, `r1.upt`, auf die
   Karte.
4. Öffne dann auf dem R1 **System > Firmware update > Via SD-card** und tippe
   auf **OK**. Die Zeile über Firmware update setzt den HiBy-Player zurück, also
   pass auf, welche du antippst.
5. Lass ihn in Ruhe, bis er fertig ist. Der R1 startet neu, entpackt GabagoolOS
   und startet es.

Das ist für die Erstinstallation. Ein GabagoolOS, das startet, wird nie
überschrieben. Hast du schon eins, lies „Später aktualisieren“.

## Von Hand, mit einer Datei

Das ist dieselbe Datei, die die Installationsseite schickt. Du brauchst einen
Computer und 500 MB freien Platz auf der Karte.

1. Lade `r1.upt` aus dem [neuesten
   Release](https://github.com/SmallGaps/gabagoolOS/releases/latest) herunter
   und lass den Namen, wie er ist.
2. Verschiebe alle anderen `.upt`-Dateien aus dem Hauptverzeichnis der Karte.
   Kopiere dann `r1.upt` ins Hauptverzeichnis, nicht in einen Ordner.
3. Wirf die Karte aus, zieh das Kabel ab und schalte den R1 ein.
4. Im HiBy-Player: **System > Firmware update > Via SD card**. Bestätige und
   lass ihn in Ruhe, bis GabagoolOS startet.
5. Liegt `r1.upt` danach noch auf der Karte, lösche die Datei.

## Von Hand, mit dem Zip

Für eine Karte, auf der GabagoolOS schon ist, oder wenn du sehen willst, was auf
deine Karte kommt.

Etwa zehn Minuten. Du brauchst den R1, sein USB-Kabel, einen Computer und die
zwei Dateien aus dem [neuesten Release](https://github.com/SmallGaps/gabagoolOS/releases/latest):

- `GabagoolOS-<version>-HiBy-R1.zip`: der Player. Er liegt auf deiner SD-Karte.
- `GabagoolOS-<version>-boot-menu.upt`: das Bootmenü. Du flashst es einmal mit
  HiBys eigenem Updater.

### 1. GabagoolOS auf die Karte bringen

Im Zip steckt ein Ordner namens `.rockbox`. Sein Name beginnt mit einem Punkt,
deshalb blendet dein Computer ihn aus. Genau das übersehen die meisten.

1. Entpacke das Zip. Du siehst `START HERE.txt` und, sobald versteckte Dateien
   angezeigt werden, den Ordner `.rockbox`.
2. Versteckte Dateien anzeigen:
   - **Mac:** Drücke im Finder Cmd + Umschalt + . (die Punkt-Taste).
   - **Windows 11:** Datei-Explorer > Anzeigen > Einblenden > Ausgeblendete Elemente.
   - **Windows 10:** Datei-Explorer > Ansicht > Haken bei Ausgeblendete Elemente.
   - **Linux und Chromebook:** Drücke Strg + H in der App Dateien.
3. Kopiere `.rockbox` ins **Hauptverzeichnis der Karte**, nicht in einen anderen
   Ordner.
   - **Ein Update, keine Erstinstallation?** Zusammenführen statt ersetzen,
     damit deine Einstellungen und Spielstände bleiben. Halte am Mac die
     **Wahltaste (⌥)** gedrückt, während du `.rockbox` auf die Karte ziehst, und
     wähle **Zusammenführen**. Unter Windows wähle **Dateien im Ziel ersetzen**
     (Windows führt Ordner zusammen).
4. Wirf die Karte am Computer aus, bevor du das Kabel abziehst.

Ist `.rockbox` einen Ordner zu tief gelandet, finden neuere Bootmenüs ihn und
verschieben ihn selbst ins Hauptverzeichnis der Karte. Dabei wird nichts
gelöscht.

### 2. Das Bootmenü flashen (einmalig)

1. Verschiebe alle anderen `.upt`-Dateien aus dem Hauptverzeichnis der Karte.
2. Kopiere `GabagoolOS-<version>-boot-menu.upt` ins Hauptverzeichnis der Karte
   und benenne die Datei in **`r1.upt`** um. HiBys Updater sucht nur nach diesem
   Namen.
3. Wirf die Karte aus, zieh das Kabel ab und schalte den R1 ein.
4. Im HiBy-Player: **System > Firmware update > Via SD card** (System >
   Firmware-Update > Über SD-Karte). Bestätige und lass ihn in Ruhe, bis er neu
   startet.
5. Lösche danach `r1.upt` von der Karte.

Fertig. Der R1 startet jetzt in GabagoolOS. Um stattdessen den HiBy-Player zu
starten, öffne in GabagoolOS **Einstellungen > System > Erweitert > Startmenü**
und tippe auf **Neu starten zum Dual-Boot**.

Egal, wie du installiert hast: Das Bootmenü ist HiBys eigene Firmware 2.1 mit
einem kleinen Menü dazu. War dein R1 auf 1.6 oder 2.0, kommt sein HiBy-Player
damit auch auf 2.1. Das ist so gewollt.

## Später aktualisieren

Verbinde dich mit dem WLAN, dann **Einstellungen > System > Softwareupdate >
Nach Updates suchen**. In Version 1.6.5 und älter findest du es unter
**Einstellungen > Softwareupdate**. Der Player lädt das Update, prüft es und
fragt, ob er neu starten soll. Deine Einstellungen, Musik, Playlists und
Spielstände bleiben immer unangetastet. Mit **Vorherige Version** auf demselben
Bildschirm gehst du zurück.

## Wenn du von einer anderen Custom-Firmware kommst

- Per WLAN oder mit der einen Datei musst du nichts vorbereiten. Liegt auf der
  Karte ein `.rockbox`-Ordner vom normalen Rockbox oder einer darauf aufbauenden
  Firmware, wird er in `.rockbox-old-1` umbenannt und bleibt auf der Karte.
- Mit dem Zip benennst du diesen Ordner zuerst selbst um, zum Beispiel in
  `.rockbox-old`, damit sich die beiden nicht vermischen.
- Firmwares, die ihre Dateien in eigenen Ordnern haben, können bleiben, wie sie
  sind. Unser Bootmenü ersetzt beim Flashen das der anderen Firmware.

Die alten Ordner kannst du später löschen, wenn du den Platz zurückhaben willst.

## Zurück zur Original-Firmware

1. Kopiere HiBys offizielle Firmware-Datei als `r1.upt` ins Hauptverzeichnis der
   Karte (verschiebe vorher alle anderen `.upt`-Dateien).
2. Öffne in GabagoolOS **Einstellungen > System > Erweitert > Startmenü** und
   tippe auf **Neu starten zum Dual-Boot**. Wähle **HiBy Player** und dann
   **System > Firmware update > Via SD card**.
3. Damit ist das Bootmenü weg. Lösche den Ordner `.rockbox`, wenn du den Platz
   zurückhaben willst. Deine Musik bleibt immer unangetastet.

## Wenn dein R1 nicht mehr startet

Das kann passieren, wenn der Akku oder die Karte ausgefallen ist, während das
Bootmenü installiert wurde. Das Installationsprogramm schreibt in den Speicher
des R1 und nicht auf deine Karte, deiner Musik sollte also nichts passiert sein.

**Gib ihm zuerst Zeit.** Eine Installation sieht aus wie ein langsamer Start und
dauert normalerweise etwa eine Minute. Lass den R1 mit eingelegter Karte 20
Minuten am Ladegerät und drück nichts. Schalte ihn dann wie gewohnt ein und
warte 5 Minuten.

**Immer noch nichts?** Halte die Ein/Aus-Taste 15 Sekunden gedrückt, um ihn
auszuschalten. Halte die Lauter-Taste gedrückt, drück dabei die Ein/Aus-Taste
und halte die Lauter-Taste noch 10 Sekunden lang gedrückt. Warte 5 Minuten. Wenn
die Bootmenü-Datei noch auf der Karte ist, wird sie so noch einmal installiert.

**Wenn das nicht hilft,** leg eine frische Datei auf die Karte. Solange der R1
nicht startet, kann der Computer die Karte nicht über ihn sehen. Du brauchst
also einen Kartenleser oder einen Computer oder ein Handy mit Kartensteckplatz.

1. Lade `GabagoolOS-<version>-boot-menu.upt` aus dem [neuesten
   Release](https://github.com/SmallGaps/gabagoolOS/releases/latest) herunter.
   Nicht das Zip und nicht die `.gbupdate`-Datei.
2. Halte die Ein/Aus-Taste 15 Sekunden gedrückt, um den R1 auszuschalten. Nimm
   die Karte heraus und steck sie in den Kartenleser.
3. Kopiere die Datei ins Hauptverzeichnis der Karte, nicht in einen Ordner, und
   benenne sie in `r1.upt` um. Gibt es schon eine `r1.upt`, ersetze sie. Gibt es
   eine `update.upt`, verschieb sie in einen Ordner.
4. Wirf die Karte aus und steck sie wieder in den R1.
5. Halte die Lauter-Taste gedrückt, drück dabei die Ein/Aus-Taste und halte die
   Lauter-Taste noch 10 Sekunden lang gedrückt.
6. Lass ihn 5 Minuten in Ruhe. Er installiert die Datei und startet von selbst.
7. Wenn er wieder läuft, lösche `r1.upt` aus dem Hauptverzeichnis der Karte.

**Startet er immer noch nicht?** Mach die Schritte 2 bis 6 noch einmal mit HiBys
eigener Firmware. Öffne im [Hilfecenter von
HiBy](https://store.hiby.com/apps/help-center) "HiBy R1 Firmware Download &
Guidance". Wähle **V2.1**, keine ältere. Damit kommt der HiBy-Player zurück und
unser Bootmenü ist weg. GabagoolOS und deine Musik bleiben auf der Karte. Wenn
der HiBy-Player offen ist, lass den R1 eine Minute an, bevor du ihn
ausschaltest.

Die Leiser-Taste hilft hier nicht. Sie öffnet unser Bootmenü, und genau das
fehlt.

Wir haben ausprobiert, die Bootmenü-Datei so zu installieren, aber nur auf einem
R1 aus der Zeit vor HiBys Firmware 2.0, der noch lief. Auf einem, der nicht mehr
startet, haben wir es nicht ausprobiert, und HiBys Dateien V2.0 und V2.1 auch
nicht.

Kommst du nicht weiter? Schreib an hello@smallgapsstudio.com und sag uns, was
auf dem Bildschirm steht.

## Wenn etwas schiefgeht

- **„GabagoolOS isn't on this card“** (GabagoolOS ist nicht auf dieser Karte):
  Der R1 findet `.rockbox` nicht im Hauptverzeichnis der Karte. Kopiere den
  Ordner dorthin (Schritt 1, mit eingeblendeten versteckten Dateien).
- **„GabagoolOS couldn't start“** (GabagoolOS konnte nicht starten): Die Dateien
  sind da, aber beschädigt, oft durch einen abgebrochenen Kopiervorgang. Kopiere
  `.rockbox` noch einmal aus dem Zip und führe die Ordner zusammen, wie beim
  Update in Schritt 1. Wähle am Mac nicht **Ersetzen**: Das löscht deine
  Einstellungen und Spielstände. **Zusammenführen** erscheint nicht, oder es
  startet immer noch nicht? Benenne `.rockbox` auf der Karte in `rockbox-old` um
  und kopiere dann den frischen Ordner. GabagoolOS startet wie neu, und deine
  alten Einstellungen und Spielstände bleiben in `rockbox-old`.
- **Er bleibt beim Startbild hängen**: Vielleicht ist eine Datei auf der Karte
  beschädigt. Halte die Ein/Aus-Taste gedrückt, bis der Bildschirm dunkel wird,
  nimm die Karte heraus und steck sie in einen Kartenleser am Computer. Öffne
  die [Installationsseite](https://smallgapsstudio.com/gabagoolos/install/) in
  Chrome oder Edge, wähle die Karte und klick auf den Knopf. Die Seite prüft
  jede Datei und ersetzt die beschädigten. Deine Einstellungen, Themes, dein
  Verlauf und deine Playlists bleiben.
- **„Cannot boot Rockbox!“**: dasselbe wie beim ersten, nur mit einem älteren
  Bootmenü.
- Drück auf diesen Bildschirmen eine beliebige Taste, um ins Bootmenü zu kommen.
  Der HiBy Player steht auch in diesem Menü.
- **Alles andere:** In GabagoolOS **Einstellungen > System > Fehlerberichte >
  Fehlerbericht erstellen**, dann schick uns die Datei
  `gabagool-report-….txt` aus dem Hauptverzeichnis der Karte in
  einem [GitHub-Issue](https://github.com/SmallGaps/gabagoolOS/issues) oder auf
  [r/GabagoolOS](https://www.reddit.com/r/GabagoolOS/).

## Pass auf deine Karte auf (Look after your card)

- Wirf die Karte immer am Computer aus, bevor du das Kabel abziehst.
- Schalte den R1 in GabagoolOS aus (Ein/Aus-Taste halten und ausschalten), statt
  den Akku leerlaufen zu lassen.
- Zeigt GabagoolOS **„SD-Karte kurz prüfen“** an, führe Erste Hilfe im
  Festplattendienstprogramm (Mac) oder Eigenschaften > Tools > Prüfen (Windows)
  aus und steck die Karte dann wieder ein.

GabagoolOS ist ein Fanprojekt und wird nicht von HiBy entwickelt oder
unterstützt. Das Flashen von Firmware geschieht auf eigene Gefahr; halte HiBys
offizielle Datei bereit.
