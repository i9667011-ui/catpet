#include "PetEngine.h"

#include <QJsonDocument>
#include <QRandomGenerator>
#include <cmath>

namespace catpet {

PetEngine::PetEngine(CoreConfig *config, QObject *parent)
    : QObject(parent), m_config(config)
{
    Q_ASSERT(m_config);

    m_speechTimer.setInterval(16);
    m_speechTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_speechTimer, &QTimer::timeout, this, &PetEngine::onSpeechTick);

    m_dismissTimer.setSingleShot(true);
    connect(&m_dismissTimer, &QTimer::timeout, this, &PetEngine::onDismissTimeout);

    m_nextTimer.setSingleShot(true);
    connect(&m_nextTimer, &QTimer::timeout, this, &PetEngine::onNextTimeout);

    m_checkTimer.setSingleShot(true);
    connect(&m_checkTimer, &QTimer::timeout, this, &PetEngine::onCheckInTimeout);

    connect(m_config, &CoreConfig::modesChanged, this, &PetEngine::onConfigModesChanged);
    connect(m_config, &CoreConfig::stateChanged, this, &PetEngine::onConfigStateChanged);
}

void PetEngine::initialize()
{
    m_dialogue.setNoRepeatWindow(m_config->state().noRepeatWindow);
    if (!m_config->modeById(m_config->state().activeMode)) {
        QString fallback = m_config->modeById(QStringLiteral("chill")) ? QStringLiteral("chill")
                                                                        : (m_config->modes().isEmpty()
                                                                               ? QString()
                                                                               : m_config->modes().first().id);
        m_config->state().activeMode = fallback;
        m_config->saveState();
    }
    emit modesChanged();
    emit modeChanged();
    emit settingsChanged();
    emit speechChanged();
    emit typingChanged();
    emit mouthChanged();
    armCheckIn();
}

QString PetEngine::pickLine(const QString &trigger) const
{
    const Mode *mode = m_config->modeById(m_config->state().activeMode);
    if (!mode)
        return QString();
    return m_dialogue.pick(*mode, trigger);
}

QVariantMap PetEngine::activeMode() const
{
    const Mode *mode = m_config->modeById(m_config->state().activeMode);
    return mode ? mode->toVariantMap() : QVariantMap{};
}

QVariantList PetEngine::modes() const
{
    QVariantList list;
    for (const Mode &m : m_config->modes())
        list.append(m.toVariantMap());
    return list;
}

QStringList PetEngine::modeIds() const
{
    QStringList ids;
    for (const Mode &m : m_config->modes())
        ids << m.id;
    return ids;
}

QVariantMap PetEngine::activeAnimation() const
{
    const Mode *mode = m_config->modeById(m_config->state().activeMode);
    return mode ? mode->animationState : QVariantMap{};
}

QString PetEngine::accentColor() const
{
    const Mode *mode = m_config->modeById(m_config->state().activeMode);
    return mode ? mode->accentColor : QStringLiteral("#d4bd99");
}

QVariantMap PetEngine::status() const
{
    QVariantMap out;
    out.insert(QStringLiteral("active_mode"), activeModeId());
    out.insert(QStringLiteral("active_name"), activeMode().value(QStringLiteral("name")));
    out.insert(QStringLiteral("accent_color"), accentColor());
    out.insert(QStringLiteral("speaking"), m_speaking);
    out.insert(QStringLiteral("bubble_text"), m_currentText);
    out.insert(QStringLiteral("muted"), muted());
    out.insert(QStringLiteral("check_in_minutes"), checkInMinutes());
    out.insert(QStringLiteral("always_on_top"), alwaysOnTop());
    out.insert(QStringLiteral("hover_pill"), hoverPill());
    out.insert(QStringLiteral("visible"), m_visible);
    QVariantList modeList;
    for (const Mode &m : m_config->modes()) {
        QVariantMap mm;
        mm.insert(QStringLiteral("id"), m.id);
        mm.insert(QStringLiteral("name"), m.name);
        mm.insert(QStringLiteral("description"), m.description);
        mm.insert(QStringLiteral("accent_color"), m.accentColor);
        mm.insert(QStringLiteral("builtin"), m.builtin);
        modeList.append(mm);
    }
    out.insert(QStringLiteral("modes"), modeList);
    out.insert(QStringLiteral("modes_path"), CoreConfig::modesPath());
    out.insert(QStringLiteral("state_path"), CoreConfig::statePath());
    out.insert(QStringLiteral("last_error"), m_lastError);
    return out;
}

QString PetEngine::cleanSpeech(const QString &text)
{
    QString clean = text.simplified();
    if (clean.size() > 420)
        clean = clean.left(417).trimmed() + QStringLiteral("...");
    return clean;
}

double PetEngine::delayForChar(QChar ch) const
{
    const double base = 1.0 / qMax(8.0, m_baseCps);
    if (ch == QLatin1Char('.') || ch == QLatin1Char('!') || ch == QLatin1Char('?'))
        return base + 0.15;
    if (ch == QLatin1Char(','))
        return base + 0.07;
    if (ch == QLatin1Char(';') || ch == QLatin1Char(':'))
        return base + 0.055;
    if (ch == QChar(0x2014) || ch == QChar(0x2026))
        return base + 0.09;
    if (ch == QLatin1Char(' '))
        return base * 0.45;
    return base;
}

void PetEngine::enqueue(const QString &text, const QString &trigger)
{
    if (text.isEmpty())
        return;
    if (m_speaking || !m_queue.isEmpty() || m_nextTimer.isActive()) {
        m_queue.enqueue({text, trigger});
        while (m_queue.size() > 3)
            m_queue.dequeue();
        return;
    }
    startNext({text, trigger});
}

void PetEngine::startNext(const Utterance &u)
{
    m_nextTimer.stop();
    m_dismissTimer.stop();
    m_currentText = u.text;
    m_visibleChars = 0;
    m_typingDone = false;
    m_charAccum = 0.0;
    m_nextCharDelay = 0.0;
    m_baseCps = m_config->state().typewriterCps;
    m_mouthPhase = 0.0;
    m_mouthClock = 0.0;
    m_mouthOpen = 0.10;
    ++m_bubbleSerial;
    m_speaking = true;
    m_speechClock.restart();
    m_speechTimer.start();
    emit speechChanged();
    emit typingChanged();
    emit mouthChanged();
}

void PetEngine::finishCurrent(bool queueDelay)
{
    m_dismissTimer.stop();
    const bool wasSpeaking = m_speaking;
    m_speaking = false;
    m_typingDone = true;
    if (m_currentText.size() > 0 && m_visibleChars < m_currentText.size())
        m_visibleChars = m_currentText.size();
    if (m_mouthOpen > 0.004 && !m_speechTimer.isActive())
        m_speechTimer.start();
    if (wasSpeaking)
        emit speechChanged();
    if (!m_queue.isEmpty()) {
        scheduleNext(queueDelay ? 240.0 : 100.0);
    }
}

void PetEngine::scheduleNext(double delayMs)
{
    m_nextTimer.start(int(delayMs));
}

void PetEngine::onSpeechTick()
{
    // m_speechClock is restarted on every tick; dt is the elapsed frame time.
    double dt = 0.016;
    if (m_speechClock.isValid())
        dt = m_speechClock.restart() / 1000.0;
    dt = qBound(0.001, dt, 0.05);

    const double oldMouth = m_mouthOpen;
    bool typedChanged = false;

    if (!m_typingDone) {
        m_charAccum += dt;
        while (m_visibleChars < m_currentText.size()) {
            if (m_charAccum < m_nextCharDelay)
                break;
            m_charAccum -= m_nextCharDelay;
            const QChar ch = m_currentText.at(m_visibleChars);
            ++m_visibleChars;
            typedChanged = true;
            m_nextCharDelay = delayForChar(ch);
            const bool vowel = QStringLiteral("aeiouyAEIOUY").contains(ch);
            m_mouthPhase += vowel ? 1.15 : 0.7;
        }
        if (m_visibleChars >= m_currentText.size()) {
            m_typingDone = true;
            const double holdMs =
                (m_config->state().bubbleSeconds + m_currentText.size() * 0.018) * 1000.0;
            m_dismissTimer.start(qBound(1800, int(holdMs), 15000));
        }
    }

    double target = 0.0;
    if (!m_typingDone) {
        m_mouthClock += dt;
        m_mouthPhase += dt * (18.0 + 4.0 * std::sin(m_mouthClock * 2.7));
        const double wave = 0.5 + 0.5 * std::sin(m_mouthPhase);
        const double gate = 0.64 + 0.36 * std::sin(m_mouthClock * 7.1 + 0.7);
        target = 0.08 + 0.62 * wave * qMax(0.16, gate);
    }

    const double blend = 1.0 - std::exp(-dt * (m_typingDone ? 17.0 : 27.0));
    m_mouthOpen += (target - m_mouthOpen) * blend;
    if (m_typingDone && m_mouthOpen < 0.008) {
        m_mouthOpen = 0.0;
        m_speechTimer.stop();
    }

    if (typedChanged)
        emit typingChanged();
    if (std::abs(m_mouthOpen - oldMouth) > 0.0015 || typedChanged)
        emit mouthChanged();
}

void PetEngine::onDismissTimeout()
{
    finishCurrent(true);
}

void PetEngine::onNextTimeout()
{
    if (m_queue.isEmpty())
        return;
    const Utterance u = m_queue.dequeue();
    startNext(u);
}

void PetEngine::armCheckIn()
{
    m_checkTimer.stop();
    const RuntimeState &s = m_config->state();
    if (m_visible && !s.muted && s.checkInMinutes > 0)
        m_checkTimer.start(s.checkInMinutes * 60 * 1000);
}

void PetEngine::onCheckInTimeout()
{
    const RuntimeState &s = m_config->state();
    if (s.muted || s.checkInMinutes <= 0 || !m_visible)
        return;
    if (m_speaking || !m_queue.isEmpty() || m_nextTimer.isActive()) {
        m_checkTimer.start(15000);
        return;
    }
    armCheckIn();
    speakTrigger(QStringLiteral("idle_check_in"));
}

void PetEngine::speakTrigger(const QString &trigger, bool replaceCurrent)
{
    if (m_config->state().muted)
        return;
    const QString line = pickLine(trigger);
    if (line.isEmpty())
        return;
    if (trigger == QStringLiteral("idle_check_in"))
        armCheckIn();
    if (replaceCurrent) {
        m_queue.clear();
        m_nextTimer.stop();
        startNext({line, trigger});
        return;
    }
    enqueue(line, trigger);
}

bool PetEngine::switchMode(const QString &id, bool announce)
{
    if (!m_config->modeById(id))
        return false;
    const bool changed = m_config->state().activeMode != id;
    m_config->state().activeMode = id;
    m_config->saveState();
    emit modeChanged();
    emit moodJolted(id, changed);
    if (announce && m_visible)
        speakTrigger(QStringLiteral("on_mode_switch"), true);
    return true;
}

void PetEngine::ask()
{
    speakTrigger(QStringLiteral("on_click"));
}

void PetEngine::prompt()
{
    speakTrigger(QStringLiteral("on_prompt"));
}

void PetEngine::greet()
{
    speakTrigger(QStringLiteral("on_start"));
}

bool PetEngine::sayText(const QString &text)
{
    if (m_config->state().muted) {
        setError(QStringLiteral("CatPet is muted. Run 'catpet unmute' first."));
        return false;
    }
    const QString clean = cleanSpeech(text);
    if (clean.isEmpty()) {
        setError(QStringLiteral("Nothing to say: the line is empty."));
        return false;
    }
    setError(QString());
    enqueue(clean, QStringLiteral("custom"));
    return true;
}

void PetEngine::dismissSpeech()
{
    if (!m_speaking && !m_nextTimer.isActive() && m_queue.isEmpty())
        return;
    finishCurrent(false);
}

void PetEngine::stopAllSpeech()
{
    m_queue.clear();
    m_nextTimer.stop();
    m_dismissTimer.stop();
    m_speaking = false;
    m_typingDone = true;
    emit speechChanged();
    if (m_mouthOpen > 0.004 && !m_speechTimer.isActive())
        m_speechTimer.start();
}

void PetEngine::clearDialogueHistory()
{
    m_dialogue.clear();
}

void PetEngine::handleEngineResume()
{
    if (m_config->state().checkInMinutes > 0 && m_visible && !m_config->state().muted &&
        !m_checkTimer.isActive())
        armCheckIn();
}

void PetEngine::setVisible(bool visible)
{
    if (m_visible == visible)
        return;
    m_visible = visible;
    if (!visible)
        stopAllSpeech();
    emit visibilityChanged();
    armCheckIn();
}

void PetEngine::setMuted(bool mute)
{
    if (m_config->state().muted == mute)
        return;
    m_config->state().muted = mute;
    m_config->saveState();
    armCheckIn();
    emit settingsChanged();
}

void PetEngine::setCheckInMinutes(int minutes)
{
    minutes = qBound(0, minutes, 240);
    if (m_config->state().checkInMinutes == minutes)
        return;
    m_config->state().checkInMinutes = minutes;
    m_config->saveState();
    armCheckIn();
    emit settingsChanged();
}

void PetEngine::setAlwaysOnTop(bool on)
{
    if (m_config->state().alwaysOnTop == on)
        return;
    m_config->state().alwaysOnTop = on;
    m_config->saveState();
    emit settingsChanged();
}

void PetEngine::setHoverPill(bool on)
{
    if (m_config->state().hoverPill == on)
        return;
    m_config->state().hoverPill = on;
    m_config->saveState();
    emit settingsChanged();
}

void PetEngine::setError(const QString &error)
{
    if (m_lastError == error)
        return;
    m_lastError = error;
    emit lastErrorChanged();
}

void PetEngine::onConfigModesChanged()
{
    if (!m_config->modeById(m_config->state().activeMode)) {
        const Mode *fallback = m_config->modeById(QStringLiteral("chill"));
        if (!fallback && !m_config->modes().isEmpty())
            fallback = &m_config->modes().first();
        m_config->state().activeMode = fallback ? fallback->id : QString();
        m_config->saveState();
    }
    m_dialogue.setNoRepeatWindow(m_config->state().noRepeatWindow);
    emit modesChanged();
    emit modeChanged();
    emit settingsChanged();
}

void PetEngine::onConfigStateChanged()
{
    m_dialogue.setNoRepeatWindow(m_config->state().noRepeatWindow);
    emit modeChanged();
    emit settingsChanged();
    armCheckIn();
}

} // namespace catpet
