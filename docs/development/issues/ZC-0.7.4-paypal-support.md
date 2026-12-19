# ZC-0.7.4 – Freiwillige Softwareunterstützung

- **Ziel:** Eine vollständig optionale PayPal.Me-Unterstützung in Desktop-App und Website anbieten.
- **Abhängigkeiten:** Keine Zahlungs-SDKs, Zahlungs-APIs, Telemetrie oder zusätzlichen Laufzeitdienste.
- **Akzeptanzkriterien:** Hilfe-Menü, About-Dialog und Spielstartdialog bieten einen unaufdringlichen Einstieg; der Dialog unterstützt feste und freie Beträge sowie mehrere Währungen; nur eine ausdrückliche Nutzeraktion öffnet den konfigurierten HTTPS-PayPal.Me-Link im Standardbrowser; ein leerer Build-Link deaktiviert die Funktion; helle/dunkle Themes und Deutsch/Englisch funktionieren; Website `/donations`, README und GitHub Funding-Datei enthalten die freiwilligen Unterstützungsinformationen und den rechtlichen Hinweis.
- **Testplan:** Qt-Tests für Betrags-/Währungslink, Dezimalwährungen, URL-Validierung, Deaktivierung und UI-Inhalte; Debug- und Release-Builds; gezielte GUI-Tests sowie vollständige relevante CTest-Suite; Übersetzungsprüfung; Laravel-Route/View-Prüfung.
- **Nicht-Ziele:** PayPal-SDK/API, Zahlungserkennung, Zahlungsdaten, Konten, Spendenbelege, steuerliche Abzugsfähigkeit oder Funktionsbeschränkungen.
- **Status:** Implementiert; GitHub Actions [50521967324](https://github.com/sf1976/ZelyraChess/actions/runs/50521967324) erfolgreich (Debug 43/43, Release 44/44, GUI-Sanitizer 7/7, Fuzzing und Wayland).
