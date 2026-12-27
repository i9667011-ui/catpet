#pragma once

#include <QColor>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace catpet {

// Canonical trigger names used by every species / mode.
inline const QStringList kTriggers = {
    QStringLiteral("on_start"), QStringLiteral("on_click"), QStringLiteral("on_mode_switch"),
    QStringLiteral("idle_check_in"), QStringLiteral("on_prompt")};

struct Mode {
    QString id;
    QString name;
    QString description;
    QString accentColor = QStringLiteral("#d4bd99");
    bool builtin = false;
    QVariantMap animationState;
    QMap<QString, QStringList> phrases;

    QColor accent() const;
    // Falls back through related triggers so a custom mode with one line still works.
    QStringList phrasesFor(const QString &trigger) const;
    QVariantMap toVariantMap() const;
};

struct RuntimeState {
    QString activeMode = QStringLiteral("chill");
    bool muted = false;
    int checkInMinutes = 0;       // 0 = off
    bool alwaysOnTop = true;      // true = overlay layer, false = top layer
    bool hoverPill = true;
    int x = -1;                   // -1 = use default bottom-right
    int y = -1;
    double typewriterCps = 42.0;
    double bubbleSeconds = 4.4;
    int noRepeatWindow = 6;
};

class CoreConfig : public QObject {
    Q_OBJECT
public:
    explicit CoreConfig(QObject *parent = nullptr);

    static QString configDir();
    static QString modesPath();
    static QString statePath();

    // Copies the bundled starter config into place if no user config exists.
    bool ensureUserConfig(QString *error = nullptr);
    bool loadModes(QString *error = nullptr);
    bool loadState();
    bool saveState(QString *error = nullptr) const;

    bool upsertMode(const QVariantMap &payload, const QString &originalId, QString *error = nullptr);
    bool deleteMode(const QString &id, QString *error = nullptr);
    // QML-facing wrappers that report failures as { ok, error, ... } maps.
    Q_INVOKABLE QVariantMap saveModeFromEditor(const QVariantMap &payload, const QString &originalId);
    Q_INVOKABLE QVariantMap deleteModeFromEditor(const QString &id);
    Q_INVOKABLE QString reloadModes();
    Q_INVOKABLE QVariantMap modeForEditor(const QString &id) const;
    Q_INVOKABLE QVariantMap animationPreset(const QString &presetId) const;
    static QString presetForNewMode();

    const QList<Mode> &modes() const { return m_modes; }
    int indexOfMode(const QString &id) const;
    const Mode *modeById(const QString &id) const;
    QString species() const { return m_species; }
    QJsonObject rawRoot() const { return m_root; }
    RuntimeState &state() { return m_state; }
    const RuntimeState &state() const { return m_state; }

    static bool parseModesObject(const QJsonObject &root, QList<Mode> &out, QString *species,
                                 QString *error);
    static QStringList parsePhraseList(const QVariant &value);
    static QString slugify(const QString &text);

signals:
    void modesChanged();
    void stateChanged();

private:
    static QJsonObject modeToJson(const Mode &mode);
    static QJsonObject normalizeModePayload(const QVariantMap &payload, const Mode *existing,
                                            bool *ok, QString *error);
    bool commitModes(const QJsonArray &modesArray, QString *error);

    QJsonObject m_root;
    QList<Mode> m_modes;
    QString m_species = QStringLiteral("cat");
    RuntimeState m_state;
};

} // namespace catpet
