# Engine-Labor unter Linux

Das Engine-Labor öffnet sich über **Engine → Engine-Labor**. Die Register führen durch **1. Einrichtung**, **2. Partien und Tabelle** und **3. Enginevergleich**. Der Ablauf ist: Teilnehmer und Regeln einstellen, Paarungen vorschauen, Start bestätigen und Ergebnisse prüfen. Die Vorschau startet keine Engine. Beim Start zeigt die Bestätigung Format, geplante Partien, Zeitmodus, Ressourcen und die lokalen Programme samt Argumenten. Das Labor startet keine Engines beim Öffnen einer Turnierdatei.

## Planen, spielen und fortsetzen

1. Plane die Paarungen in der Vorschau. Rundenturnier und Gauntlet können bis zu vier Durchgänge und Rückspiele mit Farbwechsel einplanen. K.-o.- und Schweizer Runden werden nach den bestätigten Ergebnissen der vorigen Runde festgelegt. In K.-o.-Spielen führt ein Remis zum Farbwechsel und einer Wiederholung. Die Vorschau nennt Turniergröße und geplante Partien, startet jedoch keine Engines.
2. Lade bei Bedarf eine Datei mit einzelnen Standard-FEN-Zeilen oder taggetrennten PGN-Partien. Bei PGN legst du fest, wie viele Halbzüge übernommen werden. Eine Paarung verwendet unabhängig von der Farbzuordnung dieselbe Eröffnung. Andere Paarungen greifen deterministisch auf die Eröffnungsliste zu.
3. Starte den Plan und wähle eine neue `.zct.json`-Datei. Prüfe in der Bestätigung die Programme und Ressourcen. Das Labor speichert nach jeder bestätigten Partie automatisch. **Pause** beendet laufende unbestätigte Suchen nach dem Speichern der bereits fertigen Partien.
4. Öffne eine vorhandene Turnierdatei und wähle **Starten oder fortsetzen**. Eine offene Begegnung beginnt erneut mit derselben Partie-ID und derselben Eröffnung. Bestätigte Begegnungen werden ausgelassen. Bei einer geänderten Engine-Datei meldet das Labor den Konflikt. Verwende für die neue Version ein neues Turnier.
5. Unter **Partien und Tabelle** kannst du eine gespeicherte Partie auswählen und **Partie nachspielen** wählen oder ihre Zeile doppelklicken. Die Zugfolge wird in einem neuen Partie-Tab geöffnet; die Turnierdatei bleibt unverändert. Ein Startausfall ohne aufgezeichnete Züge kann nicht nachgespielt werden und bleibt in Tabelle und CSV sichtbar.
6. Exportiere unter **Partien und Tabelle** PGN oder CSV. PGN enthält die legal gespielten Züge und Ergebnis-Tags. Ein Startausfall ohne Zug wird in CSV und Tabelle geführt. Der CSV-Bericht weist Partienummer, Spieler, Versionen, Ergebnis und Ergebnisgrund aus.

## Ressourcen, Bedenkzeit und Ausfälle

Für eine parallele Partie werden zwei CPU-Kerne und zweimal der Adressraum pro Engine reserviert. CPU-Affinität und `RLIMIT_AS` gelten für die unmittelbar gestarteten Prozesse. Die gleichzeitigen Partien müssen in das konfigurierte Budget und auf die Maschine passen. Der Lock gilt pro Nutzer für das Engine-Labor. Er umfasst andere Programme, GPU-Speicher oder selbstständig gestartete Kindprozesse nicht. Das Labor ist für vertrauenswürdige lokale Engine-Binärdateien vorgesehen.

Mit Grundzeit null wird auf feste Suchtiefe gespielt. Andernfalls läuft pro Seite eine Fischer-Uhr mit der eingestellten Zugabe. Das Suchzeitlimit dient zusätzlich als Watchdog. Nur rechtzeitig empfangene, legale Züge werden ausgeführt. Die automatische Schachentscheidung wird vor einer konfigurierten Bewertungsentscheidung berücksichtigt. Bei Flagfall erhält ein alleinstehender gegnerischer König keinen Sieg.

Die Fenster für Bewertungsentscheidungen verfolgen aufeinanderfolgende exakte UCI-Zentibauerwerte in Weißperspektive. Die Remisregel greift frühestens ab Halbzug 30, die Sieg­regel ab Halbzug 16. Unvollständige, gebundene oder fehlende Werte führen nicht zu einer Bewertungsentscheidung. CECP verarbeitet keine Bewertungen für dieses Verfahren. In gemischten Partien kann ein Fenster mit beiden Engines daher nicht fortlaufend bestätigt werden. Ein separates Halbzuglimit kann eine Partie als Remis beenden. Nach einem Engine-Fehler ist die Voreinstellung **Pausieren**. Alternativ sind ein Neustartversuch oder eine ausdrückliche Verlustwertung möglich.

## Statistische Auswertung

Wähle zwei Profile. Die Punktequote ist `(Siege + Remis/2) / Partien`. Die Elo-Differenz ist `400 · log10(Quote / (1 − Quote))`. Eine Quote von 0 oder 1 liefert keinen endlichen Punktschätzer. Das 95-%-Intervall verwendet die Wilson-Formel auf den halben Remispunkten und transformiert die Grenzen in Elo. Das ist eine Näherung.

LOS ist die einseitige Normalapproximation mit `z = (Siege − Niederlagen) / sqrt(Siege + Niederlagen)`. Ohne entschiedene Spiele wird kein LOS berechnet. Der SPRT vergleicht zwei feste Elo-Hypothesen. Unter jeder Hypothese wird dieselbe eingegebene Remiswahrscheinlichkeit verwendet; Sieg und Niederlage ergeben sich aus der logistischen Punktequote und dem halben Remisanteil. Die Log-Likelihood addiert das jeweilige Log-Verhältnis in der Reihenfolge der Speicherung. Die Grenzen sind `log(β/(1−α))` und `log((1−β)/α)`; angezeigt wird die erste erreichte Grenze. Der Test dient der Auswertung und bricht das Turnier nicht ab.

Die statistischen Größen gehen von unabhängigen Ergebnissen aus. Rückspiele aus derselben Eröffnung können korreliert sein. Intervall, LOS und SPRT sind dann nicht als kalibrierte Aussagen über die Spielstärke zu verstehen. Für eine belastbare Aussage prüfe Stichprobengröße, Farbverteilung und Eröffnungsauswahl.

## CECP und Auto232

Der lokale [CECP-v2-Adapter](https://home.hccnet.nl/h.g.muller/engine-intf.html) nutzt Standardschach mit ausgehandelten `setboard`- und `ping`-Befehlen. Er akzeptiert das übliche `move`-Format und die GNU-Chess-Zugmeldung. Für GNU Chess wird dessen Tiefenbefehl verwendet. Auto232 wurde separat [auf Machbarkeit geprüft](protocols/auto232-feasibility.md).
