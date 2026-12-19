# Öffentliches Teilen einer Partie

„Partie teilen …“ im Partiemenü lädt nur nach Bestätigung durch die Nutzerin oder den Nutzer eine PGN an `https://zelyra.eu/pgn-api/games` hoch. Der Bestätigungsdialog weist darauf hin, dass jede Person mit dem erzeugten Link die Partie ansehen kann. Abbrechen löst keine Netzwerkanfrage aus.

Die Anfrage ist ein HTTPS-POST mit `Content-Type: application/json` und ausschließlich dem JSON-Feld `pgn`. Die komplette serialisierte Anfrage ist auf 32 KiB begrenzt. Es werden weder Kontodaten noch weitere Partiedaten beigefügt. Die Oberfläche bleibt während des Requests responsiv. Antworten sind begrenzt; HTTP 422 (PGN abgelehnt), HTTP 429 (Drosselung), Netzwerkfehler und ungültige oder nicht vertrauenswürdige Antworten werden getrennt angezeigt. Nur HTTPS-Viewer-Links auf `zelyra.eu` werden akzeptiert. Der erfolgreiche Link kann kopiert oder im Browser geöffnet werden.

Die Partie wird mit dem kanonischen Serializer `core/notation/pgn::formatPgn` serialisiert. Der Exportadapter bildet den vollständigen Variantenbaum ab und schreibt Ergebnis sowie die in der aktuellen Game-Sitzung verfügbaren Standardtags. Der jetzige Game-Core speichert noch keine Partiekommentare oder frei bearbeitbaren PGN-Tags; solche Inhalte können daher aus einer laufenden Partie nicht exportiert werden, bis sie im Partiemodell verfügbar sind. Der Serializer selbst bewahrt Kommentare, Tags, NAGs und verschachtelte Varianten, wenn diese im `PgnGame` vorliegen.

API-Format und Größenlimit: [ZelyraChess PGN-Viewer](https://zelyra.eu/pgn).
