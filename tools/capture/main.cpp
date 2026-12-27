// catpet-capture: renders deterministic frames of the real overlay QML offscreen and saves
// PNGs that scripts/make-contact-sheets.sh composes into the docs/ contact sheets.

#include "core/Config.h"
#include "core/PetEngine.h"
#include "shell/Bridge.h"
#include "species/CatRig.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QMetaObject>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickView>
#include <QTimer>
#include <QVariant>
#include <cstdio>
#include <functional>
#include <vector>

using namespace catpet;

namespace {

struct Step {
    int delayMs = 0;
    std::function<void()> fn;
};

class StepRunner {
public:
    void add(int delayMs, std::function<void()> fn) { m_steps.push_back({delayMs, std::move(fn)}); }
    void start()
    {
        m_index = 0;
        runNext();
    }

private:
    void runNext()
    {
        if (m_index >= m_steps.size()) {
            QTimer::singleShot(40, qApp, &QCoreApplication::quit);
            return;
        }
        const Step step = m_steps.at(m_index++);
        QTimer::singleShot(step.delayMs, qApp, [this, step]() {
            if (step.fn)
                step.fn();
            runNext();
        });
    }

    std::vector<Step> m_steps;
    size_t m_index = 0;
};

QString argValue(const QStringList &args, const QString &flag, const QString &fallback = QString())
{
    const int i = args.indexOf(flag);
    if (i >= 0 && i + 1 < args.size())
        return args.at(i + 1);
    return fallback;
}

} // namespace

int main(int argc, char **argv)
{
    if (qEnvironmentVariableIsEmpty("CATPET_CAPTURE_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    if (qEnvironmentVariableIsEmpty("CATPET_CONFIG_DIR"))
        qputenv("CATPET_CONFIG_DIR", "/tmp/opencode/catpet-capture-config");

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("catpet-capture"));

    const QStringList rawArgs = QCoreApplication::arguments();
    const QString outDir = argValue(rawArgs, QStringLiteral("--out"), QStringLiteral("docs/frames"));
    const QString scenarioArg = argValue(rawArgs, QStringLiteral("--scenario"), QStringLiteral("all"));
    const QString backdrop = argValue(rawArgs, QStringLiteral("--backdrop"),
                                      QStringLiteral("/home/ismael/.local/state/omarchy/current/theme/backgrounds/BG1.jpg"));

    QDir().mkpath(outDir);
    const QString cfgDir = CoreConfig::configDir();
    QDir().mkpath(cfgDir);
    QFile::remove(CoreConfig::statePath());

    CoreConfig config;
    QString error;
    if (!config.ensureUserConfig(&error) || !config.loadModes(&error)) {
        fprintf(stderr, "capture: config error: %s\n", qPrintable(error));
        return 1;
    }
    config.loadState();
    config.state().activeMode = QStringLiteral("chill");
    config.state().muted = false;
    config.state().checkInMinutes = 0;
    config.state().hoverPill = true;
    config.state().alwaysOnTop = true;
    config.state().typewriterCps = 58.0;
    config.state().bubbleSeconds = 12.0;

    PetEngine engine(&config);
    engine.initialize();
    engine.setVisible(true);

    Bridge bridge(nullptr);

    qmlRegisterType<CatRig>("CatPet", 1, 0, "CatRig");
    QQuickView view;
    view.setColor(Qt::transparent);
    view.setResizeMode(QQuickView::SizeViewToRootObject);
    view.rootContext()->setContextProperty(QStringLiteral("engine"), &engine);
    view.rootContext()->setContextProperty(QStringLiteral("config"), &config);
    view.rootContext()->setContextProperty(QStringLiteral("bridge"), &bridge);
    view.rootContext()->setContextProperty(QStringLiteral("backdropUrl"), QUrl::fromLocalFile(backdrop));
    view.setSource(QUrl(QStringLiteral("qrc:/capture/Capture.qml")));
    if (view.status() == QQuickView::Error) {
        for (const QQmlError &e : view.errors())
            fprintf(stderr, "capture: QML error: %s\n", qPrintable(e.toString()));
        return 1;
    }
    view.resize(660, 650);
    view.show();

    QQuickItem *root = view.rootObject();
    QObject *cat = root ? root->findChild<QObject *>(QStringLiteral("cat")) : nullptr;
    QObject *overlay = root ? root->findChild<QObject *>(QStringLiteral("overlayRoot")) : nullptr;
    QObject *editor = root ? root->findChild<QObject *>(QStringLiteral("modeEditor")) : nullptr;
    if (!root || !cat || !overlay || !editor) {
        fprintf(stderr, "capture: could not find QML objects (root=%p cat=%p overlay=%p editor=%p)\n",
                (void *)root, (void *)cat, (void *)overlay, (void *)editor);
        return 1;
    }

    auto lineFor = [&](const QString &modeId, const QString &trigger, int index = 0) {
        const Mode *m = config.modeById(modeId);
        if (!m)
            return QStringLiteral("...");
        const QStringList lines = m->phrases.value(trigger);
        if (lines.isEmpty())
            return QStringLiteral("...");
        return lines.at(qBound(0, index, int(lines.size()) - 1));
    };

    int frameNo = 0;
    QString tag = QStringLiteral("frame");
    auto grab = [&](const QString &name) {
        QCoreApplication::processEvents();
        QImage img = view.grabWindow();
        if (img.isNull()) {
            fprintf(stderr, "capture: grabWindow returned null for %s\n", qPrintable(name));
            return;
        }
        const QString file = QStringLiteral("%1/%2_%3_%4.png").arg(outDir, tag).arg(frameNo++, 2, 10, QChar('0')).arg(name);
        if (!img.save(file))
            fprintf(stderr, "capture: could not save %s\n", qPrintable(file));
        else
            fprintf(stderr, "capture: saved %s (%dx%d)\n", qPrintable(file), img.width(), img.height());
    };
    auto poke = [&](double strength) {
        QMetaObject::invokeMethod(cat, "triggerPoke", Q_ARG(double, strength));
    };
    auto stopTalk = [&]() { engine.stopAllSpeech(); };
    auto parkPointer = [&]() { bridge.setPointer(4.0, 4.0, true); };

    StepRunner runner;
    QStringList toRun;
    if (scenarioArg == QLatin1String("all"))
        toRun << QStringLiteral("moods") << QStringLiteral("transitions") << QStringLiteral("ui");
    else
        toRun << scenarioArg.split(QLatin1Char(','), Qt::SkipEmptyParts);
    bool firstScenario = true;

    for (const QString &scenario : toRun) {
        const int lead = firstScenario ? 1500 : 500;
        firstScenario = false;

        if (scenario == QLatin1String("moods")) {
            tag = QStringLiteral("moods");
            frameNo = 0;
            runner.add(lead, [&]() {
                engine.switchMode(QStringLiteral("chill"), false);
                parkPointer();
            });
            runner.add(1500, [&]() { grab(QStringLiteral("chill-idle")); });
            runner.add(120, [&]() { engine.sayText(lineFor(QStringLiteral("chill"), QStringLiteral("on_click"), 0)); });
            runner.add(760, [&]() { grab(QStringLiteral("chill-talk")); });
            runner.add(120, [&]() { stopTalk(); });
            runner.add(260, [&]() { engine.switchMode(QStringLiteral("lockin"), false); });
            runner.add(1400, [&]() { grab(QStringLiteral("lockin-idle")); });
            runner.add(120, [&]() {
                engine.sayText(QStringLiteral("Get back to work, you ugly bastard. I can hear your tabs multiplying."));
                poke(1.15);
            });
            runner.add(185, [&]() { grab(QStringLiteral("lockin-roar")); });
            runner.add(430, [&]() { grab(QStringLiteral("lockin-talk")); });
            runner.add(120, [&]() { stopTalk(); });
            runner.add(260, [&]() { engine.switchMode(QStringLiteral("happy"), false); });
            runner.add(1500, [&]() { grab(QStringLiteral("happy-idle")); });
            runner.add(120, [&]() { engine.sayText(lineFor(QStringLiteral("happy"), QStringLiteral("on_mode_switch"), 0)); });
            runner.add(720, [&]() { grab(QStringLiteral("happy-talk")); });
            runner.add(120, [&]() { stopTalk(); });
            runner.add(260, [&]() { engine.switchMode(QStringLiteral("hype"), false); });
            runner.add(1400, [&]() { grab(QStringLiteral("hype-idle")); });
            runner.add(120, [&]() { engine.sayText(lineFor(QStringLiteral("hype"), QStringLiteral("on_mode_switch"), 0)); });
            runner.add(760, [&]() { grab(QStringLiteral("hype-talk")); });
            runner.add(120, [&]() { stopTalk(); });
            runner.add(260, nullptr);
        } else if (scenario == QLatin1String("transitions")) {
            tag = QStringLiteral("transition");
            frameNo = 0;
            runner.add(lead, [&]() {
                engine.switchMode(QStringLiteral("chill"), false);
                parkPointer();
            });
            runner.add(1500, [&]() { grab(QStringLiteral("t0000-chill-settled")); });
            QElapsedTimer clk;
            runner.add(80, [&]() {
                clk.start();
                engine.switchMode(QStringLiteral("lockin"), true);
            });
            const QList<int> targets = {70, 150, 250, 370, 520, 760, 1100, 1650, 2500, 3300};
            int prev = 0;
            for (int t : targets) {
                runner.add(t - prev, [&, t]() {
                    Q_UNUSED(t);
                    grab(QStringLiteral("t%1").arg(clk.elapsed(), 4, 10, QChar('0')));
                });
                prev = t;
            }
            runner.add(200, [&]() {
                engine.switchMode(QStringLiteral("happy"), true);
            });
            runner.add(1600, [&]() { grab(QStringLiteral("happy-after-switch")); });
            runner.add(100, nullptr);
        } else if (scenario == QLatin1String("ui")) {
            tag = QStringLiteral("ui");
            frameNo = 0;
            runner.add(lead, [&]() {
                engine.switchMode(QStringLiteral("chill"), false);
                parkPointer();
            });
            runner.add(1200, [&]() { bridge.setPointer(352.0, 330.0, true); });
            runner.add(160, [&]() { grab(QStringLiteral("hover-pill")); });
            runner.add(80, [&]() { bridge.setPointer(4.0, 4.0, true); });
            runner.add(120, [&]() {
                overlay->setProperty("editorModeId", QStringLiteral("lockin"));
                overlay->setProperty("editorOpen", true);
            });
            runner.add(520, [&]() { grab(QStringLiteral("editor-lockin")); });
            runner.add(100, [&]() { QMetaObject::invokeMethod(editor, "startNew"); });
            runner.add(360, [&]() { grab(QStringLiteral("editor-new")); });
            runner.add(100, [&]() { QMetaObject::invokeMethod(overlay, "closeEditor"); });
            runner.add(320, [&]() {
                QMetaObject::invokeMethod(overlay, "openMenu", Q_ARG(QVariant, 346.0), Q_ARG(QVariant, 128.0));
            });
            runner.add(420, [&]() { grab(QStringLiteral("quick-menu")); });
            runner.add(100, [&]() { overlay->setProperty("menuOpen", false); });
            runner.add(220, [&]() { engine.switchMode(QStringLiteral("lockin"), false); });
            runner.add(1300, [&]() { bridge.setPointer(352.0, 330.0, true); });
            runner.add(160, [&]() {
                QMetaObject::invokeMethod(overlay, "openMenu", Q_ARG(QVariant, 346.0), Q_ARG(QVariant, 128.0));
            });
            runner.add(420, [&]() { grab(QStringLiteral("quick-menu-lockin")); });
            runner.add(100, [&]() { overlay->setProperty("menuOpen", false); });
            runner.add(150, nullptr);
        } else {
            fprintf(stderr, "capture: unknown scenario '%s'\n", qPrintable(scenario));
            return 2;
        }
    }

    runner.start();
    const int rc = app.exec();
    fprintf(stderr, "capture: done, %d frames in %s\n", frameNo, qPrintable(outDir));
    return rc;
}
