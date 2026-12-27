#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QPointer>
#include <QQuickView>
#include <QRegion>
#include <QTimer>

#include "LayerShellQt/window.h"
#include "core/Config.h"
#include "core/PetEngine.h"

class Bridge;

// Native Wayland layer-shell host for the pet: transparent frameless QQuickView, click-through
// input mask, Hyprland cursor tracking, window dragging and the local IPC control socket.
class OverlayWindow : public QObject {
    Q_OBJECT
public:
    static constexpr int kW = 660;
    static constexpr int kH = 650;

    OverlayWindow(catpet::CoreConfig *config, catpet::PetEngine *engine, QObject *parent = nullptr);
    ~OverlayWindow() override;

    bool start(QString *error = nullptr);

    Bridge *bridge() const { return m_bridge; }
    bool isOverlayVisible() const { return m_visible; }
    int posX() const { return m_x; }
    int posY() const { return m_y; }
    bool pointerValid() const { return m_ptrValid; }

    // window operations (also reached from QML through Bridge)
    void showOverlay();
    void hideOverlay();
    void toggleOverlay();
    void quitApp();
    void moveTo(int x, int y);
    QVariantMap screenBounds() const;
    QVariantList visibleAppWindows() const;
    void requestKeyboard();
    void beginDrag();
    void dragUpdate();
    void dragByLocal(double dx, double dy);
    void endDrag();
    void pokeCat();
    void applyMask(const QVariantList &shapes);
    void setPointerLocal(double lx, double ly, bool valid);

    void notifyMenu();
    void notifyEditor();

private slots:
    void onCursorTick();
    void onNewConnection();
    void onClientReadyRead();
    void onClientDisconnected();
    void onEngineModeChanged();
    void onEngineSettingsChanged();
    void onEngineVisibilityChanged();

private:
    QJsonObject handleCommand(const QJsonObject &req);
    void pollCursorOnce();
    void markCursorFailure();
    void setPosition(int x, int y, bool persist);
    QRect screenGeometry() const;
    QString socketPath() const;
    QString hyprSocketPath() const;
    void updateLayer();

    catpet::CoreConfig *m_config = nullptr;
    catpet::PetEngine *m_engine = nullptr;
    QQuickView *m_view = nullptr;
    LayerShellQt::Window *m_layer = nullptr;
    Bridge *m_bridge = nullptr;
    QLocalServer *m_server = nullptr;
    QLocalSocket *m_cursor = nullptr;
    QTimer m_cursorTimer;
    QTimer m_greetTimer;
    QString m_ipcPath;

    int m_x = 0;
    int m_y = 0;
    bool m_visible = false;
    bool m_quitting = false;

    bool m_ptrValid = false;
    double m_ptrGX = 0.0, m_ptrGY = 0.0;
    int m_cursorFailures = 0;

    bool m_dragging = false;
    int m_dragOriginX = 0, m_dragOriginY = 0;
    double m_dragStartGX = 0.0, m_dragStartGY = 0.0;
    double m_dragFallbackX = 0.0, m_dragFallbackY = 0.0;

    QRegion m_lastMask;
    QHash<QLocalSocket *, QByteArray> m_ipcBuffers;
};
