#include "engine/uci/engine_registry.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace {
int failures = 0;
void expect(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    using namespace zelyrachess::engine;
    QTemporaryDir directory;
    expect(directory.isValid(), "temporary settings directory created");
    QSettings settings(directory.filePath(QStringLiteral("profiles.ini")), QSettings::IniFormat);
    const QVector<EngineProfile> expected{{QStringLiteral("Test engine"),QStringLiteral("/tmp/test engine"),{QStringLiteral("--uci"),QStringLiteral("argument with spaces")},false}};
    saveProfiles(settings, expected);
    const auto loaded=loadSavedProfiles(settings);
    expect(loaded==expected, "named engine profiles and separate arguments roundtrip");

    settings.setValue(QStringLiteral("engine/profiles_v1/count"),9999);
    expect(loadSavedProfiles(settings).size()<=64, "corrupt profile count bounded");
    settings.setValue(QStringLiteral("engine/limits/max_threads_v1"),0);
    settings.setValue(QStringLiteral("engine/limits/max_hash_mb_v1"),999999);
    settings.setValue(QStringLiteral("engine/limits/multipv_v1"),-4);
    const auto limits=ResourceLimits::load(settings);
    expect(limits.maxThreads==1, "thread count clamped to at least one");
    expect(limits.maxHashMb==16384, "hash setting clamped to supported bound");
    expect(limits.multiPv==1, "multipv count clamped to at least one");
    settings.clear();
    const auto defaults=ResourceLimits::load(settings);
    expect(defaults.maxThreads>=1 && defaults.maxThreads<=ResourceLimits::hardwareThreads(), "default thread budget fits host");
    expect(defaults.maxHashMb==256 && defaults.multiPv==1, "resource defaults bounded");
    QDir searchDir(directory.path());
    const auto enginePath=searchDir.filePath(QStringLiteral("stockfish"));
    QFile fakeExecutable(enginePath);
    expect(fakeExecutable.open(QIODevice::WriteOnly), "temporary engine fixture created");
    fakeExecutable.write("#!/bin/sh\nexit 0\n"); fakeExecutable.close();
    expect(fakeExecutable.setPermissions(QFileDevice::ReadOwner|QFileDevice::WriteOwner|QFileDevice::ExeOwner), "fixture marked executable");
    const auto detected=detectInstalledEngines({directory.path()});
    const auto stockfish=std::find_if(detected.cbegin(),detected.cend(),[&](const auto& profile) { return profile.program==QFileInfo(enginePath).canonicalFilePath(); });
    expect(stockfish!=detected.cend() && stockfish->name==QStringLiteral("Stockfish") && stockfish->autoDetected,
           "known UCI engine discovered in an additional search directory");
    return failures==0?EXIT_SUCCESS:EXIT_FAILURE;
}
