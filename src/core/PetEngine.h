#pragma once

#include "Config.h"
#include "Dialogue.h"

#include <QElapsedTimer>
#include <QObject>
#include <QQueue>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

namespace catpet {

// Species-agnostic pet brain: modes, speech queue, typewriter, nudges and state persistence.
// It knows nothing about windows, Wayland or how a cat is drawn.
class PetEngine : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString activeModeId READ activeModeId NOTIFY modeChanged)
    Q_PROPERTY(QVariantMap activeMode READ activeMode NOTIFY modeChanged)
    Q_PROPERTY(QVariantList modes READ modes NOTIFY modesChanged)
    Q_PROPERTY(QStringList modeIds READ modeIds NOTIFY modesChanged)
    Q_PROPERTY(QVariantMap activeAnimation READ activeAnimation NOTIFY modeChanged)
    Q_PROPERTY(QString accentColor READ accentColor NOTIFY modeChanged)
    Q_PROPERTY(bool speaking READ speaking NOTIFY speechChanged)
    Q_PROPERTY(QString bubbleText READ bubbleText NOTIFY speechChanged)
    Q_PROPERTY(QString visibleText READ visibleText NOTIFY typingChanged)
    Q_PROPERTY(int bubbleSerial READ bubbleSerial NOTIFY speechChanged)
    Q_PROPERTY(double mouthOpen READ mouthOpen NOTIFY mouthChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY settingsChanged)
    Q_PROPERTY(int checkInMinutes READ checkInMinutes NOTIFY settingsChanged)
    Q_PROPERTY(bool alwaysOnTop READ alwaysOnTop NOTIFY settingsChanged)
    Q_PROPERTY(bool hoverPill READ hoverPill NOTIFY settingsChanged)
    Q_PROPERTY(bool visible READ visible NOTIFY visibilityChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit PetEngine(CoreConfig *config, QObject *parent = nullptr);

    // Call once after config->loadModes() and config->loadState().
    void initialize();

    // QML / IPC API.
    Q_INVOKABLE bool switchMode(const QString &id, bool announce = true);
    Q_INVOKABLE void ask();
    Q_INVOKABLE void prompt();
    Q_INVOKABLE void greet();
    Q_INVOKABLE bool sayText(const QString &text);
    Q_INVOKABLE void dismissSpeech();
    Q_INVOKABLE void setMuted(bool muted);
    Q_INVOKABLE void setCheckInMinutes(int minutes);
    Q_INVOKABLE void setAlwaysOnTop(bool on);
    Q_INVOKABLE void setHoverPill(bool on);
    Q_INVOKABLE QVariantMap status() const;

    // Non-QML engine controls used by the overlay shell.
    void setVisible(bool visible);
    void speakTrigger(const QString &trigger, bool replaceCurrent = false);
    void stopAllSpeech();
    void clearDialogueHistory();
    void handleEngineResume(); // after a long suspend / resume, re-arm timers

    QString activeModeId() const { return m_config->state().activeMode; }
    QVariantMap activeMode() const;
    QVariantList modes() const;
    QStringList modeIds() const;
    QVariantMap activeAnimation() const;
    QString accentColor() const;
    bool speaking() const { return m_speaking; }
    QString bubbleText() const { return m_currentText; }
    QString visibleText() const { return m_currentText.left(m_visibleChars); }
    int bubbleSerial() const { return m_bubbleSerial; }
    double mouthOpen() const { return m_mouthOpen; }
    bool muted() const { return m_config->state().muted; }
    int checkInMinutes() const { return m_config->state().checkInMinutes; }
    bool alwaysOnTop() const { return m_config->state().alwaysOnTop; }
    bool hoverPill() const { return m_config->state().hoverPill; }
    bool visible() const { return m_visible; }
    QString lastError() const { return m_lastError; }

signals:
    void modeChanged();
    void modesChanged();
    void speechChanged();
    void typingChanged();
    void mouthChanged();
    void settingsChanged();
    void visibilityChanged();
    void lastErrorChanged();
    // Emitted when the active mode switched or the rig should jolt into a new mood.
    void moodJolted(const QString &modeId, bool fromUser);

private slots:
    void onSpeechTick();
    void onDismissTimeout();
    void onNextTimeout();
    void onCheckInTimeout();
    void onConfigModesChanged();
    void onConfigStateChanged();

private:
    struct Utterance {
        QString text;
        QString trigger;
    };

    void enqueue(const QString &text, const QString &trigger);
    void startNext(const Utterance &u);
    void finishCurrent(bool fadeQueueDelay);
    void armCheckIn();
    void scheduleNext(double delayMs);
    void setError(const QString &error);
    QString pickLine(const QString &trigger) const;
    double delayForChar(QChar ch) const;
    static QString cleanSpeech(const QString &text);

    CoreConfig *m_config = nullptr;
    mutable DialoguePicker m_dialogue;

    QQueue<Utterance> m_queue;
    QString m_currentText;
    int m_visibleChars = 0;
    int m_bubbleSerial = 0;
    bool m_speaking = false;
    bool m_typingDone = false;
    bool m_visible = true;
    double m_charAccum = 0.0;
    double m_nextCharDelay = 0.0;
    double m_mouthOpen = 0.0;
    double m_mouthPhase = 0.0;
    double m_mouthClock = 0.0;
    double m_baseCps = 42.0;
    QString m_lastError;
    QElapsedTimer m_speechClock;

    QTimer m_speechTimer;
    QTimer m_dismissTimer;
    QTimer m_nextTimer;
    QTimer m_checkTimer;
};

} // namespace catpet
