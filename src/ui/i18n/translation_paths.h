#pragma once
#include "runtime_paths.h"
#include <QDir>
#include <QTranslator>
namespace zelyrachess::ui {
// Build-tree and relocatable install-tree paths, in that order.
inline bool loadGermanTranslation(QTranslator& translator, const QString& executableDirectory) {
    QDir directory(executableDirectory);
    if (translator.load(directory.filePath("translations/zelyrachess_de.qm"))) return true;
    return translator.load(directory.filePath(QStringLiteral(ZELYRACHESS_INSTALLED_TRANSLATIONS_RELATIVE) + "/zelyrachess_de.qm"));
}
}
