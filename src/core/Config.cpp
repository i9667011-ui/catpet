#include "Config.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <cmath>

namespace catpet {

QColor Mode::accent() const
{
    const QColor c(accentColor);
    return c.isValid() ? c : QColor(QStringLiteral("#d4bd99"));
}

QStringList Mode::phrasesFor(const QString &trigger) const
{
    static const QMap<QString, QStringList> fallbacks = {
        {QStringLiteral("on_start"), {QStringLiteral("on_mode_switch"), QStringLiteral("on_click")}},
        {QStringLiteral("on_click"), {QStringLiteral("on_prompt"), QStringLiteral("idle_check_in")}},
        {QStringLiteral("on_mode_switch"), {QStringLiteral("on_start"), QStringLiteral("on_click")}},
        {QStringLiteral("idle_check_in"), {QStringLiteral("on_prompt"), QStringLiteral("on_click")}},
        {QStringLiteral("on_prompt"), {QStringLiteral("on_click"), QStringLiteral("on_start")}},
    };

    QStringList chain;
    chain << trigger;
    if (fallbacks.contains(trigger))
        chain << fallbacks.value(trigger);
    chain << QStringLiteral("on_click");

    for (const QString &key : chain) {
        QStringList found;
        QSet<QString> seen;
        for (const QString &raw : phrases.value(key)) {
            const QString clean = raw.trimmed();
            if (!clean.isEmpty() && !seen.contains(clean)) {
                seen.insert(clean);
                found << clean;
            }
        }
        if (!found.isEmpty())
            return found;
    }

    // Custom configs may use unusual trigger names; last resort is any line at all.
    QSet<QString> seen;
    QStringList any;
    for (auto it = phrases.cbegin(); it != phrases.cend(); ++it) {
        for (const QString &raw : it.value()) {
            const QString clean = raw.trimmed();
            if (!clean.isEmpty() && !seen.contains(clean)) {
                seen.insert(clean);
                any << clean;
            }
        }
    }
    return any;
}

QVariantMap Mode::toVariantMap() const
{
    QVariantMap triggers;
    for (const QString &t : kTriggers)
        triggers.insert(t, phrases.value(t));
    QVariantMap map;
    map.insert(QStringLiteral("id"), id);
    map.insert(QStringLiteral("name"), name);
    map.insert(QStringLiteral("description"), description);
    map.insert(QStringLiteral("accent_color"), accentColor);
    map.insert(QStringLiteral("builtin"), builtin);
    map.insert(QStringLiteral("animation_state"), animationState);
    map.insert(QStringLiteral("phrases"), triggers);
    return map;
}

QString CoreConfig::configDir()
{
    const QByteArray overrideDir = qgetenv("CATPET_CONFIG_DIR");
    if (!overrideDir.isEmpty())
        return QString::fromLocal8Bit(overrideDir);
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return QDir(base.isEmpty() ? (QDir::homePath() + QStringLiteral("/.config")) : base)
        .filePath(QStringLiteral("catpet"));
}

QString CoreConfig::modesPath()
{
    return QDir(configDir()).filePath(QStringLiteral("modes.json"));
}

QString CoreConfig::statePath()
{
    return QDir(configDir()).filePath(QStringLiteral("state.json"));
}

CoreConfig::CoreConfig(QObject *parent) : QObject(parent) {}

bool CoreConfig::ensureUserConfig(QString *error)
{
    const QString path = modesPath();
    QFile bundled(QStringLiteral(":/config/modes.json"));
    if (!bundled.exists()) {
        if (error)
            *error = QStringLiteral("Bundled starter config is missing.");
        return false;
    }
    if (!bundled.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("Could not read bundled starter config.");
        return false;
    }
    const QByteArray bundledBytes = bundled.readAll();

    if (!QFileInfo::exists(path)) {
        QDir().mkpath(configDir());
        QSaveFile out(path);
        if (!out.open(QIODevice::WriteOnly)) {
            if (error)
                *error = QStringLiteral("Could not create %1").arg(path);
            return false;
        }
        out.write(bundledBytes);
        if (!out.commit()) {
            if (error)
                *error = QStringLiteral("Could not write %1").arg(path);
            return false;
        }
        return true;
    }

    // Merge any new builtin modes from the bundled config into existing user modes.json.
    QFile existing(path);
    if (!existing.open(QIODevice::ReadOnly))
        return true;
    const QJsonDocument userDoc = QJsonDocument::fromJson(existing.readAll());
    const QJsonDocument bundledDoc = QJsonDocument::fromJson(bundledBytes);
    existing.close();
    if (!userDoc.isObject() || !bundledDoc.isObject())
        return true;

    QJsonObject userObj = userDoc.object();
    QJsonArray userModes = userObj.value(QStringLiteral("modes")).toArray();
    const QJsonArray bundledModes = bundledDoc.object().value(QStringLiteral("modes")).toArray();

    QSet<QString> existingIds;
    for (const QJsonValue &v : userModes) {
        const QString id = v.toObject().value(QStringLiteral("id")).toString();
        if (!id.isEmpty())
            existingIds.insert(id);
    }

    bool changed = false;
    for (const QJsonValue &v : bundledModes) {
        const QJsonObject bm = v.toObject();
        const QString id = bm.value(QStringLiteral("id")).toString();
        if (!id.isEmpty() && !existingIds.contains(id)) {
            userModes.append(bm);
            existingIds.insert(id);
            changed = true;
        }
    }

    if (changed) {
        userObj.insert(QStringLiteral("modes"), userModes);
        QSaveFile out(path);
        if (out.open(QIODevice::WriteOnly)) {
            out.write(QJsonDocument(userObj).toJson(QJsonDocument::Indented));
            out.commit();
        }
    }
    return true;
}

QStringList CoreConfig::parsePhraseList(const QVariant &value)
{
    QStringList raw;
    if (value.typeId() == QMetaType::QStringList) {
        raw = value.toStringList();
    } else if (value.typeId() == QMetaType::QVariantList) {
        for (const QVariant &item : value.toList()) {
            const QString s = item.toString();
            if (s.contains(QLatin1Char('\n')))
                raw << s.split(QLatin1Char('\n'));
            else
                raw << s;
        }
    } else if (value.canConvert<QString>()) {
        raw = value.toString().split(QLatin1Char('\n'));
    }

    QStringList result;
    QSet<QString> seen;
    for (const QString &line : raw) {
        QString clean = line.trimmed();
        if (clean.startsWith(QStringLiteral("- ")) || clean.startsWith(QStringLiteral("* ")))
            clean = clean.mid(2).trimmed();
        if (clean.isEmpty() || seen.contains(clean))
            continue;
        seen.insert(clean);
        result << clean;
    }
    return result;
}

QString CoreConfig::slugify(const QString &text)
{
    QString s = text.toLower().trimmed();
    s.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("-"));
    s.remove(QRegularExpression(QStringLiteral("^-+|-+$")));
    if (s.isEmpty())
        s = QStringLiteral("custom");
    return s;
}

bool CoreConfig::parseModesObject(const QJsonObject &root, QList<Mode> &out, QString *species,
                                  QString *error)
{
    out.clear();
    const QJsonValue modesValue = root.value(QStringLiteral("modes"));
    if (!modesValue.isArray()) {
        if (error)
            *error = QStringLiteral("modes.json must contain a 'modes' array.");
        return false;
    }
    if (species)
        *species = root.value(QStringLiteral("species")).toString(QStringLiteral("cat"));

    static const QRegularExpression idRe(QStringLiteral("^[a-z0-9][a-z0-9_-]*$"));
    static const QRegularExpression colorRe(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    QSet<QString> ids;
    const QJsonArray array = modesValue.toArray();
    if (array.isEmpty()) {
        if (error)
            *error = QStringLiteral("modes.json needs at least one mode.");
        return false;
    }

    for (int i = 0; i < array.size(); ++i) {
        if (!array.at(i).isObject()) {
            if (error)
                *error = QStringLiteral("Mode #%1 is not an object.").arg(i + 1);
            return false;
        }
        const QJsonObject o = array.at(i).toObject();
        Mode m;
        m.id = o.value(QStringLiteral("id")).toString().trimmed().toLower();
        if (!idRe.match(m.id).hasMatch()) {
            if (error)
                *error = QStringLiteral("Mode #%1 has an invalid id '%2' (use lowercase letters, digits, '-' or '_').")
                             .arg(i + 1)
                             .arg(m.id);
            return false;
        }
        if (ids.contains(m.id)) {
            if (error)
                *error = QStringLiteral("Duplicate mode id '%1'.").arg(m.id);
            return false;
        }
        ids.insert(m.id);
        m.name = o.value(QStringLiteral("name")).toString().trimmed();
        if (m.name.isEmpty())
            m.name = m.id;
        m.description = o.value(QStringLiteral("description")).toString().trimmed();
        const QString accent = o.value(QStringLiteral("accent_color")).toString(QStringLiteral("#d4bd99"));
        m.accentColor = colorRe.match(accent).hasMatch() ? accent.toLower() : QStringLiteral("#d4bd99");
        m.builtin = o.value(QStringLiteral("builtin")).toBool(false);
        m.animationState = o.value(QStringLiteral("animation_state")).toObject().toVariantMap();
        const QJsonObject ph = o.value(QStringLiteral("phrases")).toObject();
        for (const QString &trigger : kTriggers) {
            const QStringList lines = parsePhraseList(ph.value(trigger).toVariant());
            if (!lines.isEmpty())
                m.phrases.insert(trigger, lines);
        }
        int phraseCount = 0;
        for (const QStringList &lines : m.phrases)
            phraseCount += lines.size();
        if (phraseCount == 0) {
            if (error)
                *error = QStringLiteral("Mode '%1' has no phrases; add at least one line.").arg(m.id);
            return false;
        }
        out.append(m);
    }
    return true;
}

bool CoreConfig::loadModes(QString *error)
{
    if (!ensureUserConfig(error))
        return false;
    QFile file(modesPath());
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("Could not open %1").arg(modesPath());
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error)
            *error = QStringLiteral("modes.json is not valid JSON: %1 (line %2)")
                         .arg(parseError.errorString())
                         .arg(parseError.offset);
        return false;
    }
    const QJsonObject root = doc.object();
    QList<Mode> parsed;
    QString species;
    QString err;
    if (!parseModesObject(root, parsed, &species, &err)) {
        if (error)
            *error = err;
        return false;
    }
    m_root = root;
    m_root.insert(QStringLiteral("species"), species);
    m_modes = parsed;
    m_species = species;
    emit modesChanged();
    return true;
}

bool CoreConfig::loadState()
{
    m_state = RuntimeState{};
    QFile file(statePath());
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return false;
    const QJsonObject o = doc.object();
    m_state.activeMode = o.value(QStringLiteral("active_mode")).toString(m_state.activeMode);
    m_state.muted = o.value(QStringLiteral("muted")).toBool(false);
    m_state.checkInMinutes = o.value(QStringLiteral("check_in_minutes")).toInt(0);
    if (m_state.checkInMinutes < 0)
        m_state.checkInMinutes = 0;
    if (m_state.checkInMinutes > 0 && m_state.checkInMinutes < 1)
        m_state.checkInMinutes = 1;
    if (m_state.checkInMinutes > 240)
        m_state.checkInMinutes = 240;
    m_state.alwaysOnTop = o.value(QStringLiteral("always_on_top")).toBool(true);
    m_state.hoverPill = o.value(QStringLiteral("hover_pill")).toBool(true);
    m_state.x = o.value(QStringLiteral("x")).toInt(-1);
    m_state.y = o.value(QStringLiteral("y")).toInt(-1);
    m_state.typewriterCps = qBound(12.0, o.value(QStringLiteral("typewriter_cps")).toDouble(42.0), 120.0);
    m_state.bubbleSeconds = qBound(2.0, o.value(QStringLiteral("bubble_seconds")).toDouble(4.4), 15.0);
    m_state.noRepeatWindow = qBound(0, o.value(QStringLiteral("no_repeat_window")).toInt(6), 50);
    return true;
}

bool CoreConfig::saveState(QString *error) const
{
    QDir().mkpath(configDir());
    QJsonObject o;
    o.insert(QStringLiteral("active_mode"), m_state.activeMode);
    o.insert(QStringLiteral("muted"), m_state.muted);
    o.insert(QStringLiteral("check_in_minutes"), m_state.checkInMinutes);
    o.insert(QStringLiteral("always_on_top"), m_state.alwaysOnTop);
    o.insert(QStringLiteral("hover_pill"), m_state.hoverPill);
    if (m_state.x >= 0 && m_state.y >= 0) {
        o.insert(QStringLiteral("x"), m_state.x);
        o.insert(QStringLiteral("y"), m_state.y);
    }
    o.insert(QStringLiteral("typewriter_cps"), m_state.typewriterCps);
    o.insert(QStringLiteral("bubble_seconds"), m_state.bubbleSeconds);
    o.insert(QStringLiteral("no_repeat_window"), m_state.noRepeatWindow);
    QSaveFile out(statePath());
    if (!out.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QStringLiteral("Could not write %1").arg(statePath());
        return false;
    }
    out.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    if (!out.commit()) {
        if (error)
            *error = QStringLiteral("Could not save %1").arg(statePath());
        return false;
    }
    return true;
}

int CoreConfig::indexOfMode(const QString &id) const
{
    for (int i = 0; i < m_modes.size(); ++i)
        if (m_modes.at(i).id == id)
            return i;
    return -1;
}

const Mode *CoreConfig::modeById(const QString &id) const
{
    const int idx = indexOfMode(id);
    return idx >= 0 ? &m_modes.at(idx) : nullptr;
}

QJsonObject CoreConfig::modeToJson(const Mode &mode)
{
    QJsonObject o;
    o.insert(QStringLiteral("id"), mode.id);
    o.insert(QStringLiteral("name"), mode.name);
    o.insert(QStringLiteral("description"), mode.description);
    o.insert(QStringLiteral("accent_color"), mode.accentColor);
    if (mode.builtin)
        o.insert(QStringLiteral("builtin"), true);
    o.insert(QStringLiteral("animation_state"), QJsonObject::fromVariantMap(mode.animationState));
    QJsonObject ph;
    for (const QString &t : kTriggers) {
        const QStringList lines = mode.phrases.value(t);
        if (lines.isEmpty())
            continue;
        QJsonArray arr;
        for (const QString &line : lines)
            arr.append(line);
        ph.insert(t, arr);
    }
    o.insert(QStringLiteral("phrases"), ph);
    return o;
}

bool CoreConfig::commitModes(const QJsonArray &modesArray, QString *error)
{
    QJsonObject newRoot = m_root;
    newRoot.insert(QStringLiteral("version"), newRoot.value(QStringLiteral("version")).toInt(1));
    newRoot.insert(QStringLiteral("species"), m_species);
    newRoot.insert(QStringLiteral("modes"), modesArray);
    QList<Mode> parsed;
    QString species;
    QString err;
    if (!parseModesObject(newRoot, parsed, &species, &err)) {
        if (error)
            *error = err;
        return false;
    }
    QDir().mkpath(configDir());
    QSaveFile out(modesPath());
    if (!out.open(QIODevice::WriteOnly)) {
        if (error)
            *error = QStringLiteral("Could not write %1").arg(modesPath());
        return false;
    }
    out.write(QJsonDocument(newRoot).toJson(QJsonDocument::Indented));
    if (!out.commit()) {
        if (error)
            *error = QStringLiteral("Could not save %1").arg(modesPath());
        return false;
    }
    m_root = newRoot;
    m_modes = parsed;
    m_species = species;
    emit modesChanged();
    return true;
}

bool CoreConfig::upsertMode(const QVariantMap &payload, const QString &originalId, QString *error)
{
    int existingIdx = originalId.isEmpty() ? -1 : indexOfMode(originalId);
    if (!originalId.isEmpty() && existingIdx < 0) {
        if (error)
            *error = QStringLiteral("Mode '%1' no longer exists.").arg(originalId);
        return false;
    }
    const Mode *existing = existingIdx >= 0 ? &m_modes.at(existingIdx) : nullptr;

    QVariantMap effective = payload;
    if (effective.value(QStringLiteral("animation_state")).toMap().isEmpty()) {
        if (existing)
            effective.insert(QStringLiteral("animation_state"), existing->animationState);
        else
            effective.insert(QStringLiteral("animation_state"), animationPreset(presetForNewMode()));
    }
    const QJsonObject obj = normalizeModePayload(effective, existing, nullptr, error);
    if (obj.isEmpty())
        return false;
    QJsonObject singleRoot;
    QJsonArray singleArray;
    singleArray.append(obj);
    singleRoot.insert(QStringLiteral("modes"), singleArray);
    QList<Mode> parsed;
    QString species;
    if (!parseModesObject(singleRoot, parsed, &species, error) || parsed.isEmpty())
        return false;
    const Mode normalized = parsed.first();

    for (int i = 0; i < m_modes.size(); ++i) {
        if (i != existingIdx && m_modes.at(i).id == normalized.id) {
            if (error)
                *error = QStringLiteral("A mode with id '%1' already exists.").arg(normalized.id);
            return false;
        }
    }

    QJsonArray arr;
    for (int i = 0; i < m_modes.size(); ++i) {
        if (i == existingIdx)
            arr.append(modeToJson(normalized));
        else
            arr.append(modeToJson(m_modes.at(i)));
    }
    if (existingIdx < 0)
        arr.append(modeToJson(normalized));

    if (!commitModes(arr, error))
        return false;

    if (!originalId.isEmpty() && originalId != normalized.id && m_state.activeMode == originalId) {
        m_state.activeMode = normalized.id;
        saveState();
        emit stateChanged();
    }
    return true;
}

bool CoreConfig::deleteMode(const QString &id, QString *error)
{
    const int idx = indexOfMode(id);
    if (idx < 0) {
        if (error)
            *error = QStringLiteral("Unknown mode '%1'.").arg(id);
        return false;
    }
    if (m_modes.at(idx).builtin) {
        if (error)
            *error = QStringLiteral("Starter modes cannot be deleted (edit them instead).");
        return false;
    }
    if (m_modes.size() <= 1) {
        if (error)
            *error = QStringLiteral("At least one mode is required.");
        return false;
    }
    QJsonArray arr;
    QString fallbackId;
    for (int i = 0; i < m_modes.size(); ++i) {
        if (i == idx)
            continue;
        arr.append(modeToJson(m_modes.at(i)));
        if (fallbackId.isEmpty())
            fallbackId = m_modes.at(i).id;
    }
    if (!commitModes(arr, error))
        return false;
    if (m_state.activeMode == id) {
        m_state.activeMode = fallbackId;
        saveState();
        emit stateChanged();
    }
    return true;
}

QJsonObject CoreConfig::normalizeModePayload(const QVariantMap &payload, const Mode *existing,
                                              bool *ok, QString *error)
{
    auto fail = [&](const QString &msg) {
        if (error)
            *error = msg;
        if (ok)
            *ok = false;
        return QJsonObject();
    };

    Mode m;
    m.builtin = existing ? existing->builtin : false;

    const QString name = payload.value(QStringLiteral("name")).toString().trimmed();
    if (name.isEmpty())
        return fail(QStringLiteral("Give the mode a name."));
    m.name = name;

    QString rawId = payload.value(QStringLiteral("id")).toString().trimmed().toLower();
    if (rawId.isEmpty())
        rawId = slugify(m.name);
    rawId.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral("-"));
    rawId.replace(QRegularExpression(QStringLiteral("[^a-z0-9_-]+")), QStringLiteral("-"));
    rawId.remove(QRegularExpression(QStringLiteral("^-+|-+$")));
    static const QRegularExpression idRe(QStringLiteral("^[a-z0-9][a-z0-9_-]*$"));
    if (!idRe.match(rawId).hasMatch())
        return fail(QStringLiteral("Id must start with a letter or digit and use only a-z, 0-9, '-' or '_'."));
    m.id = rawId;
    m.description = payload.value(QStringLiteral("description")).toString().trimmed();

    const QString accent = payload.value(QStringLiteral("accent_color")).toString().trimmed().toLower();
    static const QRegularExpression colorRe(QStringLiteral("^#[0-9a-f]{6}$"));
    if (!colorRe.match(accent).hasMatch())
        return fail(QStringLiteral("Accent must be a hex color like #d94e38."));
    m.accentColor = accent;

    const QVariantMap incoming = payload.value(QStringLiteral("animation_state")).toMap();
    QVariantMap state = existing ? existing->animationState : QVariantMap{};
    if (!incoming.isEmpty()) {
        QVariantMap clean;
        for (auto it = incoming.cbegin(); it != incoming.cend(); ++it) {
            bool isNumber = false;
            const double d = it.value().toDouble(&isNumber);
            if (isNumber && std::isfinite(d))
                clean.insert(it.key(), d);
        }
        if (!clean.isEmpty())
            state = clean;
    }
    m.animationState = state;

    const QVariantMap ph = payload.value(QStringLiteral("phrases")).toMap();
    int total = 0;
    for (const QString &trigger : kTriggers) {
        const QStringList lines = parsePhraseList(ph.value(trigger));
        if (!lines.isEmpty()) {
            m.phrases.insert(trigger, lines);
            total += lines.size();
        }
    }
    if (total == 0)
        return fail(QStringLiteral("Add at least one line of dialogue."));

    if (ok)
        *ok = true;
    return modeToJson(m);
}

QVariantMap CoreConfig::modeForEditor(const QString &id) const
{
    const Mode *m = modeById(id);
    if (!m) {
        QVariantMap phrases;
        for (const QString &t : kTriggers)
            phrases.insert(t, QString());
        QVariantMap out = modeById(QStringLiteral("chill")) ? modeById(QStringLiteral("chill"))->toVariantMap()
                                                            : QVariantMap();
        out.insert(QStringLiteral("id"), QString());
        out.insert(QStringLiteral("name"), QString());
        out.insert(QStringLiteral("description"), QString());
        out.insert(QStringLiteral("accent_color"), QStringLiteral("#c2a571"));
        out.insert(QStringLiteral("builtin"), false);
        out.insert(QStringLiteral("animation_state"), animationPreset(QStringLiteral("chill")));
        out.insert(QStringLiteral("animation_preset"), QStringLiteral("chill"));
        out.insert(QStringLiteral("phrases"), phrases);
        return out;
    }
    QVariantMap out = m->toVariantMap();
    QVariantMap phrases;
    for (const QString &t : kTriggers)
        phrases.insert(t, m->phrases.value(t).join(QLatin1Char('\n')));
    out.insert(QStringLiteral("phrases"), phrases);

    QString preset = QStringLiteral("");
    for (const Mode &b : m_modes) {
        if (!b.builtin || b.id == m->id)
            continue;
        if (b.animationState == m->animationState) {
            preset = b.id;
            break;
        }
    }
    out.insert(QStringLiteral("animation_preset"), preset);
    return out;
}

QVariantMap CoreConfig::saveModeFromEditor(const QVariantMap &payload, const QString &originalId)
{
    const int idxBefore = originalId.isEmpty() ? -1 : indexOfMode(originalId);
    QString err;
    QVariantMap res;
    if (!upsertMode(payload, originalId, &err)) {
        res.insert(QStringLiteral("ok"), false);
        res.insert(QStringLiteral("error"), err.isEmpty() ? QStringLiteral("Could not save the mode.") : err);
        return res;
    }
    int idx = idxBefore >= 0 ? idxBefore : m_modes.size() - 1;
    if (idx < 0 || idx >= m_modes.size())
        idx = m_modes.size() - 1;
    res.insert(QStringLiteral("ok"), true);
    res.insert(QStringLiteral("error"), QString());
    res.insert(QStringLiteral("id"), idx >= 0 ? m_modes.at(idx).id : QString());
    return res;
}

QVariantMap CoreConfig::deleteModeFromEditor(const QString &id)
{
    QString err;
    QVariantMap res;
    if (!deleteMode(id, &err)) {
        res.insert(QStringLiteral("ok"), false);
        res.insert(QStringLiteral("error"), err.isEmpty() ? QStringLiteral("Could not delete the mode.") : err);
        return res;
    }
    res.insert(QStringLiteral("ok"), true);
    res.insert(QStringLiteral("error"), QString());
    res.insert(QStringLiteral("active_mode"), m_state.activeMode);
    return res;
}

QString CoreConfig::reloadModes()
{
    QString err;
    if (!loadModes(&err))
        return err.isEmpty() ? QStringLiteral("Could not reload modes.") : err;
    return QString();
}

QString CoreConfig::presetForNewMode()
{
    return QStringLiteral("chill");
}

QVariantMap CoreConfig::animationPreset(const QString &presetId) const
{
    const Mode *m = modeById(presetId);
    if (!m) {
        for (const Mode &candidate : m_modes) {
            if (candidate.id == QStringLiteral("chill")) {
                m = &candidate;
                break;
            }
        }
    }
    if (!m && !m_modes.isEmpty())
        m = &m_modes.first();
    return m ? m->animationState : QVariantMap{};
}

} // namespace catpet
