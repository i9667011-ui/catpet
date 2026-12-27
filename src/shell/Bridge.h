#pragma once

#include <QObject>
#include <QVariantList>

class OverlayWindow;

// Small QML-facing facade that exposes pointer state and window operations (drag, mask,
// keyboard focus) without leaking the shell classes into QML.
class Bridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(double pointerX READ pointerX NOTIFY pointerMoved)
    Q_PROPERTY(double pointerY READ pointerY NOTIFY pointerMoved)
    Q_PROPERTY(bool pointerValid READ pointerValid NOTIFY pointerMoved)
    Q_PROPERTY(bool editorOpen READ editorOpen WRITE setEditorOpen NOTIFY editorOpenChanged)
    Q_PROPERTY(bool dragging READ dragging NOTIFY draggingChanged)
public:
    explicit Bridge(OverlayWindow *window, QObject *parent = nullptr);

    double pointerX() const { return m_pointerX; }
    double pointerY() const { return m_pointerY; }
    bool pointerValid() const { return m_pointerValid; }
    bool editorOpen() const { return m_editorOpen; }
    Q_INVOKABLE void setEditorOpen(bool open);
    bool dragging() const { return m_dragging; }

    Q_INVOKABLE void setHitShapes(const QVariantList &shapes);
    Q_INVOKABLE void beginDrag();
    Q_INVOKABLE void dragUpdate();
    Q_INVOKABLE void dragByLocal(double dx, double dy);
    Q_INVOKABLE void endDrag();
    Q_INVOKABLE void poke();
    Q_INVOKABLE void requestKeyboard();
    Q_INVOKABLE void hideOverlay();
    Q_INVOKABLE void quitApp();
    Q_INVOKABLE QVariantMap screenBounds();
    Q_INVOKABLE void moveWindowTo(int x, int y);
    Q_INVOKABLE QVariantList visibleAppWindows();

    // Called by OverlayWindow.
    void setPointer(double x, double y, bool valid);
    void setDragging(bool dragging);
    void notifyMenu();
    void notifyEditor();

signals:
    void pointerMoved();
    void editorOpenChanged();
    void draggingChanged();
    void poked();
    void menuRequested();
    void editorRequested();

private:
    OverlayWindow *m_window = nullptr;
    double m_pointerX = -1000.0;
    double m_pointerY = -1000.0;
    bool m_pointerValid = false;
    bool m_editorOpen = false;
    bool m_dragging = false;
};
