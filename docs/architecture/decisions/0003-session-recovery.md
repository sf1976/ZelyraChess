# ADR 0003: Versionierte automatische Partiewiederherstellung

**Status:** angenommen, 2026-12-16. **Kontext:** Bis 0.1 fragte das Hauptfenster beim Neustart oder Schließen zwar nach, ob ein ungespeicherter Verlauf verworfen werden soll, sicherte laufende Partien jedoch nicht auf Datenträger. Ein Prozessabbruch oder Stromausfall führte zum vollständigen Verlust der Sitzung.

**Entscheidung:**
1. **Qt-unabhängige Serialisierung im Kern (`src/core/game/session.h/.cpp`):** `ZELYRA_SESSION_V1` speichert Startstellung (`initial_fen`), alle Züge in kanonischer UCI-Notation (`moves`), den aktuellen Verlaufsindex (`index`) sowie einen optionalen Remisanspruch (`claim`, `claim_index`, `claim_active`, `claim_intended`). Seit 0.3.2 schreibt die Anwendung `ZELYRA_SESSION_V2`, ergänzt um `result` für vereinbartes Remis oder Aufgabe. Der Leser akzeptiert weiterhin V1.
2. **Validierung wie nicht vertrauenswürdige Eingaben:** Beim Laden begrenzt der Parser Dateigröße (256 KiB) und Zuganzahl (20.000), validiert die Startstellung mit `Position::fromValidatedFen`, spielt jeden Zug über `Game::play()` legal nach und prüft gespeicherte Remisansprüche erneut regelkonform über `Game::claimDraw()`. Beschädigte oder manipulierte Dateien werden abgewiesen.
3. **Atomare Speicherung in der UI-Schicht (`src/ui/board/session_store.h`):** `QSaveFile` schreibt bei jeder Partieveränderung atomar in eine anwendungsspezifische Wiederherstellungsdatei (Pfad für Tests injizierbar). Bei bestätigtem Verwerfen (Neue Partie oder bestätigtem Schließen) wird die Datei entfernt. Beim nächsten Start bietet die Anwendung die Wiederherstellung einer vorhandenen gültigen Sicherung an; nicht lesbare, beschädigte oder unbekannte Dateien bleiben erhalten; die automatische Sicherung wird in dieser Sitzung ausgesetzt. Schreib- oder Löschfehler werden angezeigt.

**Folgen und Grenzen:**
- Da die Startstellung und die UCI-Zugliste statt jeder Zwischen-FEN gespeichert werden, lassen sich auch Spiele wiederherstellen, deren Folge-FEN die 4096-Byte-Importgrenze aus ADR 0002 überschreiten würde.
- Dies ist eine lineare Sitzungs-Wiederherstellung, kein PGN-Dateiformat (0.4), kein Variantenbaum (0.4) und keine SQLite-Datenbank (0.6). V1-Sitzungen bleiben rückwärts lesbar; neue Schreibvorgänge verwenden V2.

Die ursprünglich synchrone Verarbeitung wurde durch [ADR 0004](0004-async-recovery.md) abgelöst; dort sind die weiterhin offenen Grenzen beschrieben.
