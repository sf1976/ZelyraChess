#pragma once
#include "runtime_paths.h"
#include <QDir>
#include <QString>
#include <QTranslator>
namespace zelyrachess::ui {
// Build-tree and relocatable install-tree paths, in that order.
inline bool loadTranslation(QTranslator& translator, const QString& executableDirectory, const QString& langCode) {
    if (langCode.isEmpty()) return false;
    const QString fileName = QStringLiteral("zelyrachess_%1.qm").arg(langCode);
    QDir directory(executableDirectory);
    if (translator.load(directory.filePath(QStringLiteral("translations/") + fileName))) return true;
    return translator.load(directory.filePath(QStringLiteral(ZELYRACHESS_INSTALLED_TRANSLATIONS_RELATIVE) + QLatin1Char('/') + fileName));
}
inline bool loadGermanTranslation(QTranslator& translator, const QString& executableDirectory) {
    return loadTranslation(translator, executableDirectory, QStringLiteral("de"));
}
}
