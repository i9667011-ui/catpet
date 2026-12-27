#include "Dialogue.h"

#include <QRandomGenerator>

namespace catpet {

DialoguePicker::DialoguePicker(int noRepeatWindow) : m_window(noRepeatWindow) {}

void DialoguePicker::setNoRepeatWindow(int window)
{
    m_window = window;
}

QString DialoguePicker::pick(const Mode &mode, const QString &trigger)
{
    const QStringList pool = mode.phrasesFor(trigger);
    if (pool.isEmpty())
        return QString();

    QStringList &recent = m_recent[mode.id];
    const int keep = qMax(0, m_window);
    while (recent.size() > keep)
        recent.removeFirst();

    QStringList candidates;
    for (const QString &line : pool) {
        if (!recent.contains(line))
            candidates << line;
    }
    if (candidates.isEmpty()) {
        // Pool is smaller than the anti-repeat window (common for tiny custom modes).
        recent.clear();
        candidates = pool;
    }

    const int idx = QRandomGenerator::global()->bounded(candidates.size());
    const QString chosen = candidates.at(idx);
    if (keep > 0) {
        recent.append(chosen);
        while (recent.size() > keep)
            recent.removeFirst();
    }
    return chosen;
}

void DialoguePicker::clear()
{
    m_recent.clear();
}

void DialoguePicker::forgetMode(const QString &modeId)
{
    m_recent.remove(modeId);
}

} // namespace catpet
