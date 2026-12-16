# ADR 0009: Engine-gegen-Engine als kontrollierte Einzel-Suche

**Status:** angenommen.

Eine Engine-Partie verwendet zwei voneinander getrennte UCI-Prozesse. Der Partiecontroller startet pro Stellung genau eine Suche für die Seite am Zug. Er verknüpft jede Antwort mit Seite, Suchgeneration und unveränderlicher Ausgangsstellung, prüft den Zug lokal legal und gibt erst danach das Zugereignis an den Game Core weiter. Die UI bleibt für Prozessstart und Darstellung zuständig; sie darf Engine-Eingaben nie ungeprüft auf das Brett übernehmen.

Die Engines werden nicht automatisch aus einer Wiederherstellungsdatei gestartet. Wiederherstellung öffnet die gesicherte Partie als lokale, pausierte Partie; explizites erneutes Auswählen beider Programme ist erforderlich. Das verhindert, dass importierte oder beschädigte Metadaten lokale ausführbare Dateien starten.

Diese erste Version führt Suchvorgänge absichtlich sequentiell aus. Sie unterstützt keine parallelen Bretter, Ressourcenplanung oder automatisierte Turnierformate.
