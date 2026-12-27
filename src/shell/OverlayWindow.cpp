#include "OverlayWindow.h"

#include "Bridge.h"
#include "species/CatRig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPainterPath>
#include <QPolygon>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QScreen>
#include <cmath>
#include <cstdio>

using namespace catpet;

namespace {

constexpr const char *kVersion = "0.1.0";

QJsonObject rectObject(const char *key, int x, int y, int w, int h)
{
    QJsonObject o;
    o.insert(QString::fromLatin1(key), QJsonObject{{QStringLiteral("x"), x}, {QStringLiteral("y"), y},
                                                   {QStringLiteral("w"), w}, {QStringLiteral("h"), h}});
    return o;
}

} // namespace

OverlayWindow::OverlayWindow(CoreConfig *config, PetEngine *engine, QObject *parent)
    : QObject(parent), m_config(config), m_engine(engine)
{
    m_bridge = new Bridge(this, this);

    m_cursorTimer.setInterval(33);
    m_cursorTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_cursorTimer, &QTimer::timeout, this, &OverlayWindow::onCursorTick);

    m_greetTimer.setSingleShot(true);
    m_greetTimer.setInterval(800);
    connect(&m_greetTimer, &QTimer::timeout, this, [this]() {
        if (m_visible && !m_engine->muted())
            m_engine->greet();
    });

    connect(m_engine, &PetEngine::settingsChanged, this, &OverlayWindow::onEngineSettingsChanged);
    connect(m_engine, &PetEngine::modeChanged, this, &OverlayWindow::onEngineModeChanged);
    connect(m_engine, &PetEngine::visibilityChanged, this, &OverlayWindow::onEngineVisibilityChanged);
}

OverlayWindow::~OverlayWindow()
{
    if (m_server) {
        m_server->close();
        QLocalServer::removeServer(m_ipcPath);
    }
    delete m_view;
}

QRect OverlayWindow::screenGeometry() const
{
    if (QScreen *screen = QGuiApplication::primaryScreen())
        return screen->geometry();
    return QRect(0, 0, 1920, 1080);
}

QString OverlayWindow::socketPath() const
{
    QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtime.isEmpty())
        runtime = QDir::tempPath();
    return runtime + QStringLiteral("/catpet.sock");
}

QString OverlayWindow::hyprSocketPath() const
{
    const QString sig = qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE");
    if (sig.isEmpty())
        return QString();
    QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtime.isEmpty())
        runtime = QDir::tempPath();
    const QString primary = runtime + QStringLiteral("/hypr/") + sig + QStringLiteral("/.socket.sock");
    if (QFile::exists(primary))
        return primary;
    const QString alt = QStringLiteral("/tmp/hypr/") + sig + QStringLiteral("/.socket.sock");
    if (QFile::exists(alt))
        return alt;
    return primary;
}

bool OverlayWindow::start(QString *error)
{
    auto fail = [error](const QString &msg) {
        if (error)
            *error = msg;
        fprintf(stderr, "catpet: %s\n", qPrintable(msg));
        return false;
    };

    // One overlay per session: reuse the socket as a lock.
    m_ipcPath = socketPath();
    {
        QLocalSocket probe;
        probe.connectToServer(m_ipcPath);
        if (probe.waitForConnected(120)) {
            probe.disconnectFromServer();
            return fail(QStringLiteral("Another CatPet overlay is already running (socket %1).").arg(m_ipcPath));
        }
    }
    QLocalServer::removeServer(m_ipcPath);

    qmlRegisterType<CatRig>("CatPet", 1, 0, "CatRig");

    m_view = new QQuickView();
    m_view->setFlags(Qt::FramelessWindowHint);
    m_view->setColor(Qt::transparent);
    m_view->setResizeMode(QQuickView::SizeViewToRootObject);
    m_view->setTitle(QStringLiteral("CatPet"));
    m_view->setPersistentGraphics(false);
    m_view->setPersistentSceneGraph(false);

    QQmlContext *ctx = m_view->rootContext();
    ctx->setContextProperty(QStringLiteral("engine"), m_engine);
    ctx->setContextProperty(QStringLiteral("config"), m_config);
    ctx->setContextProperty(QStringLiteral("bridge"), m_bridge);

    m_layer = LayerShellQt::Window::get(m_view);
    m_layer->setLayer(LayerShellQt::Window::LayerOverlay);
    m_layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop) |
                        LayerShellQt::Window::AnchorLeft);
    m_layer->setExclusiveZone(-1);
    m_layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
    m_layer->setScope(QStringLiteral("catpet"));
    m_layer->setActivateOnShow(false);
    m_layer->setCloseOnDismissed(false);
    if (QScreen *screen = QGuiApplication::primaryScreen())
        m_layer->setScreen(screen);

    // Initial position: remembered, or bottom-right of the primary screen.
    const QRect geo = screenGeometry();
    int sx = m_config->state().x;
    int sy = m_config->state().y;
    if (sx < 0 || sy < 0) {
        sx = qMax(geo.left(), geo.right() - kW - 8);
        sy = qMax(geo.top(), geo.bottom() - kH - 2);
    }
    m_x = sx;
    m_y = sy;
    setPosition(sx, sy, false);

    m_view->resize(kW, kH);
    m_view->setSource(QUrl(QStringLiteral("qrc:/qml/Overlay.qml")));
    if (m_view->status() == QQuickView::Error) {
        QStringList errs;
        for (const QQmlError &e : m_view->errors())
            errs << e.toString();
        return fail(QStringLiteral("Failed to load QML: ") + errs.join(QStringLiteral(" | ")));
    }
    m_view->resize(kW, kH);

    updateLayer();

    m_server = new QLocalServer(this);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    connect(m_server, &QLocalServer::newConnection, this, &OverlayWindow::onNewConnection);
    if (!m_server->listen(m_ipcPath))
        return fail(QStringLiteral("Could not listen on %1: %2").arg(m_ipcPath, m_server->errorString()));

    m_cursor = new QLocalSocket(this);
    m_cursorTimer.start();

    showOverlay();
    m_greetTimer.start();
    fprintf(stderr, "catpet: overlay ready at %d,%d (socket %s)\n", m_x, m_y, qPrintable(m_ipcPath));
    return true;
}

void OverlayWindow::updateLayer()
{
    if (!m_layer)
        return;
    m_layer->setLayer(m_config->state().alwaysOnTop ? LayerShellQt::Window::LayerOverlay
                                                    : LayerShellQt::Window::LayerTop);
}

void OverlayWindow::onEngineSettingsChanged()
{
    updateLayer();
}

void OverlayWindow::onEngineModeChanged()
{
    updateLayer();
}

void OverlayWindow::onEngineVisibilityChanged()
{
}

void OverlayWindow::showOverlay()
{
    if (!m_view)
        return;
    if (!m_visible) {
        m_visible = true;
        m_view->show();
        m_engine->setVisible(true);
        m_cursorTimer.setInterval(33);
    }
}

void OverlayWindow::hideOverlay()
{
    if (!m_view || !m_visible)
        return;
    m_visible = false;
    m_engine->setVisible(false);
    m_view->hide();
    m_cursorTimer.setInterval(250);
    m_bridge->setPointer(m_ptrGX - m_x, m_ptrGY - m_y, false);
}

void OverlayWindow::toggleOverlay()
{
    if (m_visible)
        hideOverlay();
    else
        showOverlay();
}

void OverlayWindow::quitApp()
{
    if (m_quitting)
        return;
    m_quitting = true;
    if (m_server) {
        m_server->close();
        QLocalServer::removeServer(m_ipcPath);
    }
    QTimer::singleShot(30, qApp, &QCoreApplication::quit);
}

void OverlayWindow::requestKeyboard()
{
    if (!m_view || !m_view->isVisible())
        return;
    m_view->requestActivate();
}

void OverlayWindow::pokeCat()
{
    if (m_engine->muted())
        return;
    m_engine->ask();
}

void OverlayWindow::beginDrag()
{
    if (m_dragging)
        return;
    m_dragging = true;
    m_dragOriginX = m_x;
    m_dragOriginY = m_y;
    m_dragStartGX = m_ptrGX;
    m_dragStartGY = m_ptrGY;
    m_dragFallbackX = 0.0;
    m_dragFallbackY = 0.0;
    m_bridge->setDragging(true);
    m_cursorTimer.setInterval(16);
}

void OverlayWindow::dragUpdate()
{
    if (!m_dragging || !m_ptrValid)
        return;
    const int nx = m_dragOriginX + int(std::lround(m_ptrGX - m_dragStartGX));
    const int ny = m_dragOriginY + int(std::lround(m_ptrGY - m_dragStartGY));
    moveTo(nx, ny);
}

void OverlayWindow::dragByLocal(double dx, double dy)
{
    if (!m_dragging || m_ptrValid)
        return;
    m_dragFallbackX += dx;
    m_dragFallbackY += dy;
    const int nx = m_dragOriginX + int(std::lround(m_dragFallbackX));
    const int ny = m_dragOriginY + int(std::lround(m_dragFallbackY));
    moveTo(nx, ny);
}

void OverlayWindow::endDrag()
{
    if (!m_dragging)
        return;
    m_dragging = false;
    m_bridge->setDragging(false);
    m_cursorTimer.setInterval(m_visible ? 33 : 250);
    m_config->state().x = m_x;
    m_config->state().y = m_y;
    m_config->saveState();
}

void OverlayWindow::moveTo(int x, int y)
{
    setPosition(x, y, false);
}

void OverlayWindow::setPosition(int x, int y, bool persist)
{
    const QRect geo = screenGeometry();
    // Allow the overlay window's empty padding to extend past screen edges so the small
    // cat (centered around x=279, y=480 inside kW x kH) can reach all 4 screen edges.
    const int minX = geo.left() - 270;
    const int maxX = geo.right() - 385;
    const int minY = geo.top() - 470;
    const int maxY = geo.bottom() - 575;
    x = qBound(minX, x, qMax(minX, maxX));
    y = qBound(minY, y, qMax(minY, maxY));
    const bool changed = (x != m_x || y != m_y);
    m_x = x;
    m_y = y;
    if (m_layer)
        m_layer->setMargins(QMargins(m_x, m_y, 0, 0));
    if (changed && m_ptrValid)
        m_bridge->setPointer(m_ptrGX - m_x, m_ptrGY - m_y, true);
    if (persist) {
        m_config->state().x = m_x;
        m_config->state().y = m_y;
        m_config->saveState();
    }
}

QVariantMap OverlayWindow::screenBounds() const
{
    const QRect geo = screenGeometry();
    const int minX = geo.left() - 270;
    const int maxX = geo.right() - 385;
    const int minY = geo.top() - 470;
    const int maxY = geo.bottom() - 575;
    QVariantMap m;
    m.insert(QStringLiteral("minX"), minX);
    m.insert(QStringLiteral("maxX"), qMax(minX, maxX));
    m.insert(QStringLiteral("minY"), minY);
    m.insert(QStringLiteral("maxY"), qMax(minY, maxY));
    m.insert(QStringLiteral("x"), m_x);
    m.insert(QStringLiteral("y"), m_y);
    m.insert(QStringLiteral("screenX"), geo.left());
    m.insert(QStringLiteral("screenY"), geo.top());
    m.insert(QStringLiteral("screenW"), geo.width());
    m.insert(QStringLiteral("screenH"), geo.height());
    return m;
}

QVariantList OverlayWindow::visibleAppWindows() const
{
    QVariantList out;
    const QString path = hyprSocketPath();
    if (path.isEmpty() || !QFile::exists(path))
        return out;

    auto query = [&path](const QByteArray &cmd) -> QByteArray {
        QLocalSocket sock;
        sock.connectToServer(path);
        if (!sock.waitForConnected(25))
            return {};
        sock.write(cmd);
        if (!sock.waitForBytesWritten(25))
            return {};
        QByteArray buf;
        while (sock.waitForReadyRead(25))
            buf += sock.readAll();
        return buf;
    };

    const QJsonDocument wsDoc = QJsonDocument::fromJson(query("j/activeworkspace"));
    const int activeWs = wsDoc.isObject() ? wsDoc.object().value(QStringLiteral("id")).toInt(-1) : -1;

    const QJsonDocument clientsDoc = QJsonDocument::fromJson(query("j/clients"));
    if (!clientsDoc.isArray())
        return out;

    for (const QJsonValue &v : clientsDoc.array()) {
        const QJsonObject o = v.toObject();
        if (!o.value(QStringLiteral("mapped")).toBool(true) || o.value(QStringLiteral("hidden")).toBool(false))
            continue;
        if (activeWs >= 0) {
            const int wsId = o.value(QStringLiteral("workspace")).toObject().value(QStringLiteral("id")).toInt(-2);
            if (wsId != activeWs)
                continue;
        }
        const QJsonArray at = o.value(QStringLiteral("at")).toArray();
        const QJsonArray sz = o.value(QStringLiteral("size")).toArray();
        if (at.size() < 2 || sz.size() < 2)
            continue;
        const int w = sz.at(0).toInt();
        const int h = sz.at(1).toInt();
        if (w < 60 || h < 60)
            continue;
        QVariantMap item;
        item.insert(QStringLiteral("x"), at.at(0).toInt());
        item.insert(QStringLiteral("y"), at.at(1).toInt());
        item.insert(QStringLiteral("w"), w);
        item.insert(QStringLiteral("h"), h);
        QString cls = o.value(QStringLiteral("class")).toString();
        if (cls.isEmpty())
            cls = o.value(QStringLiteral("title")).toString();
        item.insert(QStringLiteral("name"), cls);
        out.append(item);
    }
    return out;
}

void OverlayWindow::setPointerLocal(double lx, double ly, bool valid)
{
    if (!m_view || !m_view->isVisible()) {
        m_bridge->setPointer(lx, ly, false);
        return;
    }
    m_bridge->setPointer(lx, ly, valid);
}

void OverlayWindow::markCursorFailure()
{
    ++m_cursorFailures;
    if (m_ptrValid) {
        m_ptrValid = false;
        setPointerLocal(0, 0, false);
    }
    if (m_cursorFailures >= 8) {
        if (m_cursor && m_cursor->state() != QLocalSocket::UnconnectedState)
            m_cursor->abort();
        if (m_cursorTimer.interval() < 800) {
            m_cursorTimer.setInterval(800);
            m_cursorFailures = 6;
        }
    }
}

void OverlayWindow::pollCursorOnce()
{
    if (!m_cursor)
        return;
    const QString path = hyprSocketPath();
    if (path.isEmpty() || !QFile::exists(path)) {
        markCursorFailure();
        return;
    }

    if (m_cursor->state() != QLocalSocket::ConnectedState) {
        if (m_cursor->state() != QLocalSocket::UnconnectedState)
            m_cursor->abort();
        m_cursor->connectToServer(path);
        if (!m_cursor->waitForConnected(20)) {
            markCursorFailure();
            return;
        }
    }

    m_cursor->write("cursorpos");
    if (!m_cursor->waitForBytesWritten(20)) {
        m_cursor->abort();
        markCursorFailure();
        return;
    }

    QByteArray data;
    for (int i = 0; i < 4 && !data.contains(','); ++i) {
        if (!m_cursor->waitForReadyRead(20)) {
            if (m_cursor->bytesAvailable() == 0)
                break;
        }
        data += m_cursor->readAll();
    }
    // Drain anything left over so the next reply starts clean.
    if (m_cursor->bytesAvailable() > 0)
        m_cursor->readAll();

    const int comma = data.indexOf(',');
    if (comma <= 0) {
        m_cursor->abort();
        markCursorFailure();
        return;
    }
    bool okX = false, okY = false;
    const QByteArray xs = data.left(comma).trimmed();
    const QByteArray ys = data.mid(comma + 1).trimmed();
    const double gx = xs.toDouble(&okX);
    const double gy = ys.toDouble(&okY);
    if (!okX || !okY) {
        m_cursor->abort();
        markCursorFailure();
        return;
    }

    m_cursorFailures = 0;
    if (m_cursorTimer.interval() != (m_dragging ? 16 : 33) && m_visible)
        m_cursorTimer.setInterval(m_dragging ? 16 : 33);

    const bool changed = !m_ptrValid || gx != m_ptrGX || gy != m_ptrGY;
    m_ptrValid = true;
    m_ptrGX = gx;
    m_ptrGY = gy;
    if (changed || !m_bridge->pointerValid()) {
        if (m_dragging) {
            dragUpdate();
            if (m_bridge->pointerValid())
                m_bridge->setPointer(gx - m_x, gy - m_y, true);
        } else {
            m_bridge->setPointer(gx - m_x, gy - m_y, true);
        }
    }
}

void OverlayWindow::onCursorTick()
{
    if (!m_visible)
        return;
    pollCursorOnce();
}

void OverlayWindow::applyMask(const QVariantList &shapes)
{
    if (!m_view)
        return;
    QRegion region;
    for (const QVariant &v : shapes) {
        const QVariantMap m = v.toMap();
        const QString kind = m.value(QStringLiteral("kind")).toString();
        if (kind == QLatin1String("ellipse")) {
            const double cx = m.value(QStringLiteral("cx")).toDouble();
            const double cy = m.value(QStringLiteral("cy")).toDouble();
            const double rx = std::abs(m.value(QStringLiteral("rx")).toDouble());
            const double ry = std::abs(m.value(QStringLiteral("ry")).toDouble());
            const double ang = m.value(QStringLiteral("angle")).toDouble() * M_PI / 180.0;
            const double ca = std::cos(ang), sa = std::sin(ang);
            constexpr int N = 26;
            QPolygon poly;
            poly.reserve(N);
            for (int i = 0; i < N; ++i) {
                const double t = 2.0 * M_PI * double(i) / double(N);
                const double px = std::cos(t) * (rx + 2.0);
                const double py = std::sin(t) * (ry + 2.0);
                poly << QPoint(int(std::lround(cx + px * ca - py * sa)),
                               int(std::lround(cy + px * sa + py * ca)));
            }
            region += QRegion(poly, Qt::WindingFill);
        } else if (kind == QLatin1String("round")) {
            QPainterPath path;
            const QRectF r(m.value(QStringLiteral("x")).toDouble(), m.value(QStringLiteral("y")).toDouble(),
                           m.value(QStringLiteral("w")).toDouble(), m.value(QStringLiteral("h")).toDouble());
            const double radius = qMin(m.value(QStringLiteral("r")).toDouble(), qMin(r.width(), r.height()) / 2.0);
            path.addRoundedRect(r.adjusted(-1, -1, 1, 1), radius, radius);
            region += QRegion(path.toFillPolygon().toPolygon());
        } else if (kind == QLatin1String("rect")) {
            region += QRect(int(m.value(QStringLiteral("x")).toDouble()), int(m.value(QStringLiteral("y")).toDouble()),
                            int(m.value(QStringLiteral("w")).toDouble()), int(m.value(QStringLiteral("h")).toDouble()));
        }
    }
    if (region.isEmpty() || region == m_lastMask)
        return;
    m_lastMask = region;
    m_view->setMask(region);
}

void OverlayWindow::notifyMenu()
{
    if (!m_visible)
        showOverlay();
    requestKeyboard();
    m_bridge->notifyMenu();
}

void OverlayWindow::notifyEditor()
{
    if (!m_visible)
        showOverlay();
    m_bridge->notifyEditor();
}

void OverlayWindow::onNewConnection()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        m_ipcBuffers.insert(socket, QByteArray());
        connect(socket, &QLocalSocket::readyRead, this, &OverlayWindow::onClientReadyRead);
        connect(socket, &QLocalSocket::disconnected, this, &OverlayWindow::onClientDisconnected);
        if (socket->bytesAvailable() > 0)
            onClientReadyRead();
    }
}

void OverlayWindow::onClientReadyRead()
{
    auto *socket = qobject_cast<QLocalSocket *>(sender());
    if (!socket || !m_ipcBuffers.contains(socket))
        return;
    QByteArray &buf = m_ipcBuffers[socket];
    buf += socket->readAll();
    while (true) {
        const int nl = buf.indexOf('\n');
        if (nl < 0)
            break;
        const QByteArray line = buf.left(nl).trimmed();
        buf.remove(0, nl + 1);
        if (line.isEmpty())
            continue;

        QJsonParseError perr{};
        const QJsonDocument doc = QJsonDocument::fromJson(line, &perr);
        QJsonObject response;
        if (perr.error != QJsonParseError::NoError || !doc.isObject()) {
            response.insert(QStringLiteral("ok"), false);
            response.insert(QStringLiteral("error"), QStringLiteral("invalid JSON request"));
        } else {
            response = handleCommand(doc.object());
        }
        QByteArray out = QJsonDocument(response).toJson(QJsonDocument::Compact);
        out.append('\n');
        socket->write(out);
        socket->flush();
        m_ipcBuffers.remove(socket);
        socket->disconnectFromServer();
        return;
    }
}

void OverlayWindow::onClientDisconnected()
{
    auto *socket = qobject_cast<QLocalSocket *>(sender());
    if (!socket)
        return;
    m_ipcBuffers.remove(socket);
    socket->deleteLater();
}

QJsonObject OverlayWindow::handleCommand(const QJsonObject &req)
{
    const QString cmd = req.value(QStringLiteral("cmd")).toString().trimmed().toLower();
    QJsonObject res;
    res.insert(QStringLiteral("ok"), true);
    res.insert(QStringLiteral("cmd"), cmd);
    auto err = [&res](const QString &msg) {
        res.insert(QStringLiteral("ok"), false);
        res.insert(QStringLiteral("error"), msg);
        return res;
    };

    if (cmd == QLatin1String("ping")) {
        res.insert(QStringLiteral("pong"), true);
        res.insert(QStringLiteral("pid"), double(QCoreApplication::applicationPid()));
        res.insert(QStringLiteral("version"), QString::fromLatin1(kVersion));
        res.insert(QStringLiteral("visible"), m_visible);
        return res;
    }

    if (cmd == QLatin1String("status")) {
        res = QJsonObject::fromVariantMap(m_engine->status());
        res.insert(QStringLiteral("ok"), true);
        res.insert(QStringLiteral("cmd"), cmd);
        res.insert(QStringLiteral("pid"), double(QCoreApplication::applicationPid()));
        res.insert(QStringLiteral("version"), QString::fromLatin1(kVersion));
        res.insert(QStringLiteral("window"), rectObject("self", m_x, m_y, kW, kH));
        res.insert(QStringLiteral("socket"), m_ipcPath);
        res.insert(QStringLiteral("cursor_tracking"), m_ptrValid);
        return res;
    }

    if (cmd == QLatin1String("modes")) {
        const QVariantMap st = m_engine->status();
        res.insert(QStringLiteral("modes"), QJsonArray::fromVariantList(st.value(QStringLiteral("modes")).toList()));
        res.insert(QStringLiteral("active_mode"), m_engine->activeModeId());
        return res;
    }

    if (cmd == QLatin1String("mode")) {
        QString id = req.value(QStringLiteral("id")).toString().trimmed().toLower();
        if (req.value(QStringLiteral("next")).toBool() || id == QLatin1String("next")) {
            const QList<Mode> &modes = m_config->modes();
            if (modes.isEmpty())
                return err(QStringLiteral("No modes are configured."));
            const int idx = m_config->indexOfMode(m_engine->activeModeId());
            id = modes.at((idx + 1) % modes.size()).id;
        }
        if (id.isEmpty()) {
            res.insert(QStringLiteral("active_mode"), m_engine->activeModeId());
            res.insert(QStringLiteral("active_name"), m_engine->activeMode().value(QStringLiteral("name")).toString());
            return res;
        }
        if (!m_engine->switchMode(id, true))
            return err(QStringLiteral("Unknown mode '%1'. Available: %2").arg(id, m_engine->modeIds().join(QStringLiteral(", "))));
        res.insert(QStringLiteral("active_mode"), m_engine->activeModeId());
        res.insert(QStringLiteral("active_name"), m_engine->activeMode().value(QStringLiteral("name")).toString());
        res.insert(QStringLiteral("muted"), m_engine->muted());
        return res;
    }

    if (cmd == QLatin1String("say")) {
        if (!m_visible)
            showOverlay();
        const QString text = req.value(QStringLiteral("text")).toString();
        if (text.trimmed().isEmpty()) {
            if (m_engine->muted())
                return err(QStringLiteral("CatPet is muted. Run 'catpet unmute' first."));
            m_engine->ask();
        } else if (!m_engine->sayText(text)) {
            return err(m_engine->lastError());
        }
        res.insert(QStringLiteral("text"), m_engine->bubbleText());
        return res;
    }

    if (cmd == QLatin1String("ask")) {
        if (!m_visible)
            showOverlay();
        if (m_engine->muted())
            return err(QStringLiteral("CatPet is muted. Run 'catpet unmute' first."));
        m_engine->ask();
        res.insert(QStringLiteral("text"), m_engine->bubbleText());
        return res;
    }

    if (cmd == QLatin1String("prompt")) {
        if (!m_visible)
            showOverlay();
        if (m_engine->muted())
            return err(QStringLiteral("CatPet is muted. Run 'catpet unmute' first."));
        m_engine->prompt();
        res.insert(QStringLiteral("text"), m_engine->bubbleText());
        return res;
    }

    if (cmd == QLatin1String("greet")) {
        if (!m_visible)
            showOverlay();
        if (m_engine->muted())
            return err(QStringLiteral("CatPet is muted. Run 'catpet unmute' first."));
        m_engine->greet();
        res.insert(QStringLiteral("text"), m_engine->bubbleText());
        return res;
    }

    if (cmd == QLatin1String("show")) {
        showOverlay();
        res.insert(QStringLiteral("visible"), true);
        return res;
    }
    if (cmd == QLatin1String("hide")) {
        hideOverlay();
        res.insert(QStringLiteral("visible"), false);
        return res;
    }
    if (cmd == QLatin1String("toggle")) {
        toggleOverlay();
        res.insert(QStringLiteral("visible"), m_visible);
        return res;
    }
    if (cmd == QLatin1String("mute")) {
        const bool on = req.contains(QStringLiteral("on")) ? req.value(QStringLiteral("on")).toBool() : true;
        m_engine->setMuted(on);
        if (on && m_visible)
            m_engine->stopAllSpeech();
        res.insert(QStringLiteral("muted"), m_engine->muted());
        return res;
    }
    if (cmd == QLatin1String("unmute")) {
        m_engine->setMuted(false);
        res.insert(QStringLiteral("muted"), false);
        return res;
    }
    if (cmd == QLatin1String("checkin")) {
        if (req.contains(QStringLiteral("minutes"))) {
            bool ok = false;
            int minutes = 0;
            const QJsonValue mv = req.value(QStringLiteral("minutes"));
            if (mv.isString()) {
                const QString s = mv.toString().trimmed().toLower();
                if (s == QLatin1String("off") || s == QLatin1String("0") || s.isEmpty())
                    minutes = 0;
                else
                    minutes = s.toInt(&ok);
                if (!ok && minutes != 0)
                    return err(QStringLiteral("Check-in interval must be off, 15, 30 or 60 minutes."));
            } else {
                minutes = mv.toInt(-1);
            }
            if (minutes < 0)
                return err(QStringLiteral("Check-in interval must be off, 15, 30 or 60 minutes."));
            m_engine->setCheckInMinutes(minutes);
        }
        res.insert(QStringLiteral("check_in_minutes"), m_engine->checkInMinutes());
        return res;
    }
    if (cmd == QLatin1String("pin")) {
        if (req.contains(QStringLiteral("on")))
            m_engine->setAlwaysOnTop(req.value(QStringLiteral("on")).toBool());
        res.insert(QStringLiteral("always_on_top"), m_engine->alwaysOnTop());
        return res;
    }
    if (cmd == QLatin1String("hover")) {
        if (req.contains(QStringLiteral("on")))
            m_engine->setHoverPill(req.value(QStringLiteral("on")).toBool());
        res.insert(QStringLiteral("hover_pill"), m_engine->hoverPill());
        return res;
    }
    if (cmd == QLatin1String("menu")) {
        notifyMenu();
        return res;
    }
    if (cmd == QLatin1String("edit")) {
        notifyEditor();
        return res;
    }
    if (cmd == QLatin1String("dismiss")) {
        m_engine->dismissSpeech();
        return res;
    }
    if (cmd == QLatin1String("reload")) {
        QString e;
        if (!m_config->loadModes(&e))
            return err(e);
        res.insert(QStringLiteral("modes"), m_config->modes().size());
        return res;
    }
    if (cmd == QLatin1String("quit")) {
        res.insert(QStringLiteral("bye"), true);
        m_server->close();
        QLocalServer::removeServer(m_ipcPath);
        QTimer::singleShot(60, qApp, &QCoreApplication::quit);
        return res;
    }

    return err(QStringLiteral("Unknown command '%1'. Try ping, status, say, mode, toggle.").arg(cmd));
}
