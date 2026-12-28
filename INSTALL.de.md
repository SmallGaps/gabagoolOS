[English](INSTALL.md)

# GabagoolOS auf dem HiBy R1 installieren

Etwa zehn Minuten. Du brauchst den R1, sein USB-Kabel, einen Computer und die
zwei Dateien aus dem [neuesten Release](https://github.com/SmallGaps/gabagoolOS/releases/latest):

- `GabagoolOS-<version>-HiBy-R1.zip`: der Player. Er liegt auf deiner SD-Karte.
- `GabagoolOS-<version>-boot-menu.upt`: das Bootmenü. Du flashst es einmal mit
  HiBys eigenem Updater.

Es läuft auf R1-Geräten mit HiBy-Firmware 1.6 und 2.0, auch auf den neueren, die
schon mit 2.0 ausgeliefert werden.

## Bevor du anfängst

1. Lade den R1 auf mindestens 50 %.
2. Sichere deine SD-Karte.
3. Lade die offizielle R1-Firmware aus dem Hilfecenter von HiBy herunter
   (https://store.hiby.com/apps/help-center) und bewahre sie gut auf. Damit
   kommst du zurück zur Original-Firmware.

## 1. GabagoolOS auf die Karte bringen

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

## 2. Das Bootmenü flashen (einmalig)

1. Verschiebe alle anderen `.upt`-Dateien aus dem Hauptverzeichnis der Karte.
2. Kopiere `GabagoolOS-<version>-boot-menu.upt` ins Hauptverzeichnis der Karte
   und benenne die Datei in **`r1.upt`** um. HiBys Updater sucht nur nach diesem
   Namen.
3. Wirf die Karte aus, zieh das Kabel ab und schalte den R1 ein.
4. Im HiBy-Player: **System > Firmware update > Via SD card** (System >
   Firmware-Update > Über SD-Karte). Bestätige und lass ihn in Ruhe, bis er neu
   startet.
5. Lösche danach `r1.upt` von der Karte.

Das Bootmenü ist HiBys eigene Firmware 2.0 mit einem kleinen Menü dazu. War dein
R1 auf 1.6, kommt sein HiBy-Player damit auch auf 2.0. Das ist so gewollt.

Fertig. Der R1 startet jetzt in GabagoolOS. Um stattdessen den HiBy-Player zu
starten, **halte beim Einschalten die Leiser-Taste gedrückt**.

## Später aktualisieren

Verbinde dich mit dem WLAN, dann **Einstellungen > Softwareupdate > Nach Updates
suchen**. Der Player lädt das Update, prüft es und fragt, ob er neu starten
soll. Deine Einstellungen, Musik, Playlists und Spielstände bleiben immer
unangetastet. Mit **Vorherige Version** auf demselben Bildschirm gehst du zurück.

## Wenn du von einer anderen Custom-Firmware kommst

1. Liegt auf der Karte schon ein `.rockbox`-Ordner dieser Firmware (das normale
   Rockbox und darauf aufbauende Firmwares nutzen einen), benenne ihn zuerst um,
   zum Beispiel in `.rockbox-old`, damit sich die beiden nicht vermischen.
   Firmwares, die ihre Dateien in eigenen Ordnern haben, können bleiben, wie sie
   sind.
2. Mach dann die Schritte 1 und 2 oben. Unser Bootmenü ersetzt beim Flashen das
   der anderen Firmware.

Die alten Ordner kannst du später löschen, wenn du den Platz zurückhaben willst.

## Zurück zur Original-Firmware

1. Kopiere HiBys offizielle Firmware-Datei als `r1.upt` ins Hauptverzeichnis der
   Karte (verschiebe vorher alle anderen `.upt`-Dateien).
2. Halte die Leiser-Taste gedrückt, während du den R1 einschaltest, wähle **HiBy
   Player** und dann **System > Firmware update > Via SD card**.
3. Damit ist das Bootmenü weg. Lösche den Ordner `.rockbox`, wenn du den Platz
   zurückhaben willst. Deine Musik bleibt immer unangetastet.

## Wenn etwas schiefgeht

- **„GabagoolOS isn't on this card“** (GabagoolOS ist nicht auf dieser Karte):
  Der R1 findet `.rockbox` nicht im Hauptverzeichnis der Karte. Kopiere den
  Ordner dorthin (Schritt 1, mit eingeblendeten versteckten Dateien).
- **„GabagoolOS couldn't start“** (GabagoolOS konnte nicht starten): Die Dateien
  sind da, aber beschädigt, oft durch einen abgebrochenen Kopiervorgang. Kopiere
  einen frischen `.rockbox`-Ordner aus dem Zip, ersetze damit den alten und
  schalte den R1 wieder ein.
- **„Cannot boot Rockbox!“**: dasselbe wie beim ersten, nur mit einem älteren
  Bootmenü.
- Drück auf diesen Bildschirmen eine beliebige Taste, um ins Bootmenü zu kommen.
  Von dort startet der HiBy Player immer.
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
