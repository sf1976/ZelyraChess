# ADR 0001: Unabhängiger Kern und native Oberfläche

Status: angenommen für das Fundament. C++23 bildet das Regelwerk ohne Widgets ab; Qt Widgets ist auf die Desktop-Schicht begrenzt. CMake bietet einen separaten Core-only-Build, damit Regeln ohne grafische Umgebung getestet werden können. Qt wird beim normalen Build verpflichtend gesucht. Engine- und Datenbankarchitektur sind noch nicht implementiert. Der Projektverantwortliche hat GPL-3.0-or-later bestätigt; Drittanbieterbedingungen werden separat geprüft.
