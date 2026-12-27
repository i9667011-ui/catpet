#include "core/Config.h"
#include "core/PetEngine.h"
#include "shell/OverlayWindow.h"

#include <QGuiApplication>
#include <QQuickStyle>
#include <QTimer>
#include <csignal>
#include <cstdio>

namespace {
volatile std::sig_atomic_t g_quitRequested = 0;
void onSignal(int)
{
    g_quitRequested = 1;
}
} // namespace

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("catpet"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("CatPet"));
    QGuiApplication::setOrganizationName(QStringLiteral("catpet"));
    QGuiApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QGuiApplication::setDesktopFileName(QStringLiteral("catpet"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);

    catpet::CoreConfig config;
    QString error;
    if (!config.ensureUserConfig(&error)) {
        fprintf(stderr, "catpet: could not create user config: %s\n", qPrintable(error));
        return 1;
    }
    if (!config.loadModes(&error)) {
        fprintf(stderr, "catpet: could not load modes: %s\n", qPrintable(error));
        return 1;
    }
    config.loadState();

    catpet::PetEngine engine(&config);
    engine.initialize();

    OverlayWindow window(&config, &engine);
    if (!window.start(&error)) {
        fprintf(stderr, "catpet: %s\n", qPrintable(error));
        return 1;
    }

    QTimer signalTimer;
    signalTimer.setInterval(300);
    QObject::connect(&signalTimer, &QTimer::timeout, &app, [&]() {
        if (g_quitRequested)
            app.quit();
    });
    signalTimer.start();

    return app.exec();
}
