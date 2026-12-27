#include "Bridge.h"

#include "OverlayWindow.h"
#include "core/PetEngine.h"

#include <cmath>

Bridge::Bridge(OverlayWindow *window, QObject *parent) : QObject(parent), m_window(window) {}

void Bridge::setEditorOpen(bool open)
{
    if (m_editorOpen == open)
        return;
    m_editorOpen = open;
    emit editorOpenChanged();
    if (open && m_window)
        m_window->requestKeyboard();
}

void Bridge::setPointer(double x, double y, bool valid)
{
    if (m_pointerValid == valid && std::abs(x - m_pointerX) < 0.4 && std::abs(y - m_pointerY) < 0.4)
        return;
    m_pointerX = x;
    m_pointerY = y;
    m_pointerValid = valid;
    emit pointerMoved();
}

void Bridge::setDragging(bool dragging)
{
    if (m_dragging == dragging)
        return;
    m_dragging = dragging;
    emit draggingChanged();
}

void Bridge::notifyMenu()
{
    emit menuRequested();
}

void Bridge::notifyEditor()
{
    emit editorRequested();
}

void Bridge::setHitShapes(const QVariantList &shapes)
{
    if (m_window)
        m_window->applyMask(shapes);
}

void Bridge::beginDrag()
{
    if (m_window)
        m_window->beginDrag();
}

void Bridge::dragUpdate()
{
    if (m_window)
        m_window->dragUpdate();
}

void Bridge::dragByLocal(double dx, double dy)
{
    if (m_window)
        m_window->dragByLocal(dx, dy);
}

void Bridge::endDrag()
{
    if (m_window)
        m_window->endDrag();
}

void Bridge::poke()
{
    emit poked();
    if (m_window)
        m_window->pokeCat();
}

void Bridge::requestKeyboard()
{
    if (m_window)
        m_window->requestKeyboard();
}

void Bridge::hideOverlay()
{
    if (m_window)
        m_window->hideOverlay();
}

void Bridge::quitApp()
{
    if (m_window)
        m_window->quitApp();
}

QVariantMap Bridge::screenBounds()
{
    return m_window ? m_window->screenBounds() : QVariantMap();
}

void Bridge::moveWindowTo(int x, int y)
{
    if (m_window)
        m_window->moveTo(x, y);
}

QVariantList Bridge::visibleAppWindows()
{
    return m_window ? m_window->visibleAppWindows() : QVariantList();
}
