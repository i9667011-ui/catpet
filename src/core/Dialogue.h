#pragma once

#include "Config.h"

#include <QHash>
#include <QStringList>

namespace catpet {

// Picks lines without repeating anything from the recent window, per mode.
class DialoguePicker {
public:
    explicit DialoguePicker(int noRepeatWindow = 6);
    void setNoRepeatWindow(int window);
    QString pick(const Mode &mode, const QString &trigger);
    void clear();
    void forgetMode(const QString &modeId);

private:
    int m_window = 6;
    QHash<QString, QStringList> m_recent; // oldest -> newest
};

} // namespace catpet
