#include "CatRig.h"

#include <QPainter>
#include <cmath>

namespace catpet {

namespace {

const char *kKeys[] = {
    "tail_speed", "tail_curl", "tail_sway", "tail_tension",
    "ear_angle", "ear_pin", "ear_perk", "ear_twitch",
    "eye_open", "eye_squint", "eye_smile", "eye_sharp", "pupil_size",
    "brow_angle", "brow_height", "head_tilt", "head_forward",
    "breathing_rate", "breath_depth", "body_puff", "body_lean",
    "shake", "bounce", "purr", "paw_tap", "loaf", "stand",
    "fx_anger", "fx_sparkle", "fx_focus", "whisker_tension"};

const double kDefaults[] = {
    0.20, 0.50, 0.33, 0.30,
    -3.0, 0.0, 0.10, 0.35,
    0.55, 0.25, 0.05, 0.08, 0.60,
    -0.03, 0.03, -2.0, 0.05,
    0.20, 0.50, 0.05, 0.05,
    0.0, 0.05, 0.15, 0.05, 0.45, 0.0,
    0.0, 0.10, 0.0, 0.20};

const double kMin[] = {
    0.0, -0.4, 0.0, 0.0, -60.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.25,
    -1.0, -0.5, -16.0, 0.0, 0.04, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0};

const double kMax[] = {
    4.0, 1.4, 1.3, 1.2, 45.0, 1.2, 1.3, 1.5, 1.2, 1.0, 1.0, 1.0, 1.3,
    1.0, 1.0, 16.0, 1.3, 1.2, 1.3, 1.0, 1.3, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0,
    1.0, 1.0, 1.0, 1.0};

inline double smooth01(double x)
{
    x = qBound(0.0, x, 1.0);
    return x * x * (3.0 - 2.0 * x);
}

inline double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

} // namespace

void CatRig::Spring::step(double dt, double stiffness, double damping)
{
    if (dt <= 0.0)
        return;
    const double accel = stiffness * (target - value) - damping * velocity;
    velocity += accel * dt;
    value += velocity * dt;
}

CatRig::CatRig(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setOpaquePainting(false);
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::NoButton);
    m_rng.seed(QRandomGenerator::global()->generate());
    ensurePolished();

    for (int i = 0; i < P_Count; ++i) {
        m_spring[i].value = m_spring[i].target = kDefaults[i];
        switch (i) {
        case P_TailSpeed:
        case P_TailCurl:
        case P_TailSway:
        case P_TailTension:
            m_k[i] = 38.0; m_c[i] = 10.5; break;
        case P_BreathRate:
        case P_BreathDepth:
            m_k[i] = 22.0; m_c[i] = 8.0; break;
        case P_Loaf:
        case P_Stand:
            m_k[i] = 46.0; m_c[i] = 12.0; break;
        case P_Bounce:
            m_k[i] = 40.0; m_c[i] = 10.0; break;
        case P_Purr:
            m_k[i] = 30.0; m_c[i] = 8.0; break;
        case P_EarAngle:
        case P_EarPin:
        case P_EarPerk:
            m_k[i] = 82.0; m_c[i] = 16.0; break;
        case P_FxAnger:
        case P_FxSparkle:
        case P_FxFocus:
            m_k[i] = 52.0; m_c[i] = 13.5; break;
        case P_WhiskerTension:
            m_k[i] = 45.0; m_c[i] = 12.0; break;
        case P_HeadTilt:
            m_k[i] = 70.0; m_c[i] = 14.0; break;
        case P_HeadForward:
            m_k[i] = 60.0; m_c[i] = 14.0; break;
        case P_BodyPuff:
        case P_BodyLean:
            m_k[i] = 58.0; m_c[i] = 14.0; break;
        case P_Shake:
            m_k[i] = 80.0; m_c[i] = 14.0; break;
        default:
            m_k[i] = 95.0; m_c[i] = 18.5; break;
        }
    }

    m_pop.value = m_pop.target = 0.0;
    m_earKick[0].value = m_earKick[0].target = 0.0;
    m_earKick[1].value = m_earKick[1].target = 0.0;
    m_flickPulse.value = m_flickPulse.target = 0.0;

    m_earBase[0] = QPointF(223.0, 154.0);
    m_earBase[1] = QPointF(317.0, 154.0);

    m_tailAngles[0].value = -0.35;
    for (int i = 0; i < kTailN; ++i)
        m_tailAngles[i].target = m_tailAngles[i].value;

    updateTargets(true);
    m_poseInit = true;
    computeTransforms();
    computeTail(0.0);
    buildHitShapes();

    m_timer.setInterval(16);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &CatRig::onTick);
    m_clock.start();
    m_timer.start();
}

void CatRig::setAnimationState(const QVariantMap &state)
{
    if (m_state == state && m_poseInit)
        return;
    m_state = state;
    updateTargets(!m_poseInit);
    m_poseInit = true;
    emit animationStateChanged();
}

void CatRig::setAccentColor(const QString &color)
{
    const QColor c(color);
    if (!c.isValid() || color == m_accentColor)
        return;
    m_accentColor = color;
    m_accentTarget = c;
    if (!m_poseInit)
        m_accentCur = c;
    emit accentColorChanged();
}

void CatRig::setMouthOpen(double open)
{
    open = qBound(0.0, open, 1.5);
    if (std::abs(open - m_mouthOpenProp) < 0.0005)
        return;
    m_mouthOpenProp = open;
    emit mouthOpenChanged();
}

void CatRig::setGazeX(double x)
{
    x = qBound(-1.0, x, 1.0);
    if (std::abs(x - m_gazePropX) < 0.0005)
        return;
    m_gazePropX = x;
    emit gazeChanged();
}

void CatRig::setGazeY(double y)
{
    y = qBound(-1.0, y, 1.0);
    if (std::abs(y - m_gazePropY) < 0.0005)
        return;
    m_gazePropY = y;
    emit gazeChanged();
}

void CatRig::setGazeStrength(double s)
{
    s = qBound(0.0, s, 1.0);
    if (std::abs(s - m_gazePropStrength) < 0.0005)
        return;
    m_gazePropStrength = s;
    emit gazeChanged();
}

void CatRig::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    if (m_active) {
        m_clock.restart();
        m_timer.start();
    } else {
        m_timer.stop();
    }
    emit activeChanged();
}

void CatRig::setStanding(bool standing)
{
    m_hasStandingOverride = true;
    if (m_standing == standing)
        return;
    m_standing = standing;
    m_spring[P_Stand].target = standing ? 1.0 : 0.0;
    if (standing)
        m_spring[P_Loaf].target = 0.0;
    triggerPop(0.35);
    emit standingChanged();
}

void CatRig::setRunSpeed(double speed)
{
    speed = qBound(0.0, speed, 2.0);
    if (std::abs(speed - m_runSpeed) < 0.001)
        return;
    m_runSpeed = speed;
    emit runSpeedChanged();
}

void CatRig::setFacing(int facing)
{
    facing = (facing < 0) ? -1 : 1;
    if (m_facing == facing)
        return;
    m_facing = facing;
    emit facingChanged();
}

void CatRig::updateTargets(bool snap)
{
    for (int i = 0; i < P_Count; ++i) {
        bool ok = false;
        double v = m_state.value(QString::fromLatin1(kKeys[i])).toDouble(&ok);
        if (!ok || !std::isfinite(v))
            v = kDefaults[i];
        v = qBound(kMin[i], v, kMax[i]);
        if (i == P_Stand && m_hasStandingOverride)
            v = m_standing ? 1.0 : 0.0;
        m_spring[i].target = v;
        if (snap) {
            m_spring[i].value = v;
            m_spring[i].velocity = 0.0;
        }
    }
    if (!m_hasStandingOverride) {
        const bool nextStand = m_spring[P_Stand].target > 0.5;
        if (m_standing != nextStand) {
            m_standing = nextStand;
            emit standingChanged();
        }
    }
    m_earTwitchRate = m_spring[P_EarTwitch].value;
    if (snap) {
        m_pop.value = m_pop.target = 0.0;
        m_pop.velocity = 0.0;
        m_earKick[0].value = m_earKick[0].target = 0.0;
        m_earKick[1].value = m_earKick[1].target = 0.0;
        m_earKick[0].velocity = m_earKick[1].velocity = 0.0;
        m_accentCur = m_accentTarget;
    }
}

QPointF CatRig::rotateDeg(QPointF v, double deg)
{
    const double r = deg * M_PI / 180.0;
    const double c = std::cos(r), s = std::sin(r);
    return QPointF(v.x() * c - v.y() * s, v.x() * s + v.y() * c);
}

QPointF CatRig::mapPivot(QPointF pt, QPointF pivotRest, QPointF pivotWorld, double rotDeg,
                         double sx, double sy)
{
    const QPointF d((pt.x() - pivotRest.x()) * sx, (pt.y() - pivotRest.y()) * sy);
    return pivotWorld + rotateDeg(d, rotDeg);
}

QPointF CatRig::bodyMap(QPointF pt) const
{
    return mapPivot(pt, QPointF(kCx, kGround), QPointF(kCx + m_bodyX, kGround + m_bodyY),
                    m_bodyRot, m_bodySx, m_bodySy);
}

QPointF CatRig::headMap(QPointF pt) const
{
    const QPointF pivotWorld = m_neckW + QPointF(m_headDx, m_headDy);
    return mapPivot(pt, QPointF(kCx, 286.0), pivotWorld, m_headRot, m_headScale, m_headScale);
}

void CatRig::onTick()
{
    double dt = m_clock.isValid() ? m_clock.restart() / 1000.0 : 0.016;
    dt = qBound(0.001, dt, 0.04);
    advance(dt);
}

void CatRig::advance(double dt)
{
    m_time += dt;

    for (int i = 0; i < P_Count; ++i)
        m_spring[i].step(dt, m_k[i], m_c[i]);

    m_pop.step(dt, 130.0, 8.4);
    m_earKick[0].step(dt, 150.0, 9.5);
    m_earKick[1].step(dt, 150.0, 9.5);
    m_flickPulse.step(dt, 42.0, 7.5);

    const double accentA = 1.0 - std::exp(-dt * 7.0);
    m_accentCur = QColor(
        int(lerp(m_accentCur.red(), m_accentTarget.red(), accentA)),
        int(lerp(m_accentCur.green(), m_accentTarget.green(), accentA)),
        int(lerp(m_accentCur.blue(), m_accentTarget.blue(), accentA)));

    const double ga = 1.0 - std::exp(-dt * 9.0);
    m_gSX += (m_gazePropX - m_gSX) * ga;
    m_gSY += (m_gazePropY - m_gSY) * ga;
    m_gS += (m_gazePropStrength - m_gS) * ga;
    m_earTwitchRate = p(P_EarTwitch);

    // ---- random blinking, including occasional double-blinks -------------------------
    if (m_secondBlinkWait >= 0.0) {
        m_secondBlinkWait -= dt;
        if (m_secondBlinkWait <= 0.0) {
            m_secondBlinkWait = -1.0;
            m_blinking = true;
            m_blinkT = 0.0;
            m_blinkDur = 0.16;
        }
    }
    if (m_blinking) {
        m_blinkT += dt;
        const double u = qBound(0.0, m_blinkT / m_blinkDur, 1.0);
        if (m_blinkT >= m_blinkDur) {
            m_blinking = false;
            m_blinkCur = 0.0;
            if (m_rng.bounded(100) < 28) {
                m_secondBlinkWait = 0.12 + 0.08 * (m_rng.generateDouble());
            } else {
                m_blinkWait = 2.1 + 3.2 * m_rng.generateDouble();
            }
        } else {
            // quick close, short hold, slightly slower opening
            if (u < 0.34)
                m_blinkCur = smooth01(u / 0.34);
            else if (u < 0.55)
                m_blinkCur = 1.0;
            else
                m_blinkCur = 1.0 - smooth01((u - 0.55) / 0.45);
        }
    } else {
        m_blinkWait -= dt;
        if (m_blinkWait <= 0.0) {
            m_blinking = true;
            m_blinkT = 0.0;
            m_blinkDur = 0.18 + 0.06 * m_rng.generateDouble();
        }
        m_blinkCur = 0.0;
    }

    // ---- ear twitches, tail flicks and occasional yawn/stretch ------------------------
    m_earTwitchWait -= dt;
    if (m_earTwitchWait <= 0.0) {
        m_earTwitchWait = (2.2 + 3.8 * m_rng.generateDouble()) / (0.5 + 1.7 * m_earTwitchRate);
        triggerEarTwitch(m_rng.bounded(4));
    }

    m_flickWait -= dt;
    if (m_flickWait <= 0.0) {
        m_flickWait = 1.9 + 2.6 * m_rng.generateDouble();
        if (p(P_FxFocus) > 0.35 && !m_roarActive && p(P_EarPin) < 0.6)
            triggerTailFlick(m_rng.bounded(2) ? 1.0 : -1.0);
    }

    m_idleYawnWait -= dt;
    if (m_idleYawnWait <= 0.0) {
        m_idleYawnWait = 17.0 + 16.0 * m_rng.generateDouble();
        if (!m_yawnActive && !m_stretchActive && p(P_FxAnger) < 0.35 && p(P_FxFocus) < 0.45 &&
            p(P_EyeSmile) < 0.6 && m_mouthOpenProp < 0.04 && !m_blinking) {
            triggerStretch();
            triggerYawn();
        }
    }

    // ---- transient envelopes -----------------------------------------------------------
    if (m_yawnActive) {
        m_yawnT += dt;
        const double u = m_yawnT / m_yawnDur;
        if (u >= 1.0) {
            m_yawnActive = false;
            m_yawnEnv = 0.0;
        } else {
            m_yawnEnv = smooth01(u / 0.26) * (1.0 - smooth01((u - 0.58) / 0.42));
        }
    }
    if (m_stretchActive) {
        m_stretchT += dt;
        const double u = m_stretchT / m_stretchDur;
        if (u >= 1.0) {
            m_stretchActive = false;
            m_stretchEnv = 0.0;
        } else {
            m_stretchEnv = smooth01(u / 0.26) * (1.0 - smooth01((u - 0.56) / 0.44));
        }
    }
    if (m_roarActive) {
        m_roarT += dt;
        const double u = m_roarT / m_roarDur;
        if (u >= 1.0) {
            m_roarActive = false;
            m_roarEnv = 0.0;
        } else {
            m_roarEnv = (smooth01(u / 0.10) * (1.0 - smooth01((u - 0.46) / 0.54))) *
                        qBound(0.0, m_roarStrength, 1.3);
        }
    }

    // ---- phase accumulators ------------------------------------------------------------
    const double twoPi = 2.0 * M_PI;
    m_breathPhase += dt * twoPi * qMax(0.03, p(P_BreathRate));
    if (m_breathPhase > twoPi)
        m_breathPhase = std::fmod(m_breathPhase, twoPi);
    m_bouncePhase += dt * twoPi * (2.3 + 1.5 * p(P_Bounce));
    if (m_bouncePhase > twoPi)
        m_bouncePhase = std::fmod(m_bouncePhase, twoPi);
    m_purrPhase += dt * twoPi * 21.0;
    if (m_purrPhase > twoPi)
        m_purrPhase = std::fmod(m_purrPhase, twoPi);
    m_tailPhase += dt * twoPi * qMax(0.0, p(P_TailSpeed));
    if (m_tailPhase > twoPi)
        m_tailPhase = std::fmod(m_tailPhase, twoPi);
    m_pawPhase += dt * twoPi * (1.2 + 1.9 * p(P_PawTap) + 0.4 * p(P_Bounce));
    if (m_runSpeed > 0.01) {
        m_runPhase += dt * (11.0 * m_runSpeed);
        if (m_runPhase > twoPi)
            m_runPhase = std::fmod(m_runPhase, twoPi);
    } else {
        m_runPhase = 0.0;
    }
    if (m_pawPhase > twoPi)
        m_pawPhase = std::fmod(m_pawPhase, twoPi);

    computeTransforms();
    computeTail(dt);
    m_flickEnergy = qMin(1.0, std::abs(m_tailAngles[kTailN - 1].velocity) * 0.30 +
                                  std::abs(m_tailAngles[kTailN - 2].velocity) * 0.18);

    ++m_tickCount;
    if (m_tickCount % 3 == 0) {
        buildHitShapes();
        emit hitShapesChanged();
    }
    update();
}

void CatRig::computeTransforms()
{
    const double breath = std::sin(m_breathPhase) * p(P_BreathDepth);
    const double bounceH = std::fabs(std::sin(m_bouncePhase)) * p(P_Bounce);
    const double purr = std::sin(m_purrPhase) * p(P_Purr);
    const double shakeAmt = p(P_Shake);
    const double effectiveStand = (m_runSpeed > 0.01) ? 0.0 : p(P_Stand);
    const double loaf = p(P_Loaf) * (1.0 - effectiveStand);
    const double stand = effectiveStand;
    const double puff = p(P_BodyPuff);
    const double lean = p(P_BodyLean);
    const double forward = p(P_HeadForward);
    const double gsx = m_gSX * m_gS;
    const double gsy = m_gSY * m_gS;

    m_breath = breath;
    m_bounceH = bounceH;
    m_shakeX = (std::sin(m_time * 47.1) + 0.6 * std::sin(m_time * 71.3 + 0.4)) * 1.10 * shakeAmt +
               m_roarEnv * std::sin(m_time * 61.0) * 2.3;
    m_shakeY = (std::sin(m_time * 53.3 + 1.3) + 0.5 * std::sin(m_time * 67.1)) * 0.80 * shakeAmt +
               m_roarEnv * std::sin(m_time * 57.0 + 0.5) * 1.1;

    const double swayX = 2.1 * std::sin(m_time * 0.31 + 0.4) * (0.45 + 0.55 * loaf) + gsx * 1.6;
    const double weightTilt = 0.65 * std::sin(m_time * 0.27 + 1.1);
    m_popCur = m_pop.value;
    const double pop = m_popCur;

    m_bodySx = 1.0 + breath * 0.018 + puff * 0.040 + loaf * 0.036 + lean * 0.015 -
               stand * 0.14 - m_stretchEnv * 0.012 - pop * 0.030 + gsx * 0.008;
    m_bodySy = 1.0 + breath * 0.024 + puff * 0.012 - loaf * 0.052 + stand * 0.10 +
               m_stretchEnv * 0.045 + pop * 0.065 + lean * 0.010;
    m_bodySx = qBound(0.76, m_bodySx, 1.25);
    m_bodySy = qBound(0.80, m_bodySy, 1.32);

    const double runBounce = (m_runSpeed > 0.01) ? std::abs(std::sin(m_runPhase)) * 14.0 * m_runSpeed : 0.0;
    const double runTilt = (m_runSpeed > 0.01) ? 7.5 * m_runSpeed : 0.0;

    m_bodyX = swayX + purr * 0.75 + m_shakeX + gsx * 1.2;
    m_bodyY = -bounceH * 5.0 + loaf * 5.0 - stand * 58.0 - runBounce + purr * 0.22 - m_stretchEnv * 7.0 +
              m_shakeY + gsy * 1.5;
    m_bodyRot = weightTilt * 0.45 + runTilt + m_shakeX * 0.06 - gsx * 0.5 + pop * 0.8;

    m_neckW = mapPivot(QPointF(kCx, 286.0), QPointF(kCx, kGround),
                       QPointF(kCx + m_bodyX, kGround + m_bodyY), m_bodyRot, m_bodySx, m_bodySy);

    m_headRot = p(P_HeadTilt) + gsx * 2.0 + weightTilt * 0.5 + m_stretchEnv * 4.5 -
                m_yawnEnv * 4.0 - pop * 2.4 + gsy * 0.8;
    m_headDx = gsx * 5.0 + m_shakeX * 0.35 + pop * 1.0;
    m_headDy = -breath * 1.8 - bounceH * 1.4 - m_stretchEnv * 2.0 -
               qMax(pop, 0.0) * 4.5 + forward * 5.5 + loaf * 4.5 + gsy * 2.6 + purr * 0.15 -
               m_yawnEnv * 2.5 - m_roarEnv * 1.2;
    m_headDy = qBound(-14.0, m_headDy, 14.0);
    m_headScale = 1.0 + forward * 0.035 - loaf * 0.014 + m_stretchEnv * 0.008 + puff * 0.006 +
                  pop * 0.024;

    const double earPin = qBound(0.0, p(P_EarPin), 1.2);
    const double earPerk = p(P_EarPerk);
    const double earAngle = p(P_EarAngle);
    const double pos = qMax(0.0, earAngle);
    const double neg = qMin(0.0, earAngle);
    const double baseL = -8.0 + earPerk * 7.0 + pos * 0.20 + neg * 0.55 - earPin * 68.0;
    const double baseR = +8.0 - earPerk * 7.0 - pos * 0.20 - neg * 0.55 + earPin * 68.0;
    const double idleL = 1.4 * std::sin(m_time * 0.63 + 0.3) + 0.6 * std::sin(m_time * 1.7);
    const double idleR = 1.4 * std::sin(m_time * 0.58 + 1.9) + 0.6 * std::sin(m_time * 1.9 + 0.7);

    m_earRot[0] = baseL + idleL + m_earKick[0].value;
    m_earRot[1] = baseR + idleR + m_earKick[1].value;
    m_earSx[0] = m_earSx[1] = 1.0 + earPin * 0.05;
    m_earSy[0] = m_earSy[1] = 1.0 - earPin * 0.10 + m_stretchEnv * 0.02;
    m_earOffX[0] = -earPin * 4.0 + earPerk * 2.0;
    m_earOffY[0] = earPin * 8.0 - earPerk * 3.0;
    m_earOffX[1] = +earPin * 4.0 - earPerk * 2.0;
    m_earOffY[1] = earPin * 8.0 - earPerk * 3.0;
}

void CatRig::computeTail(double dt)
{
    const double curl = p(P_TailCurl);
    const double sway = p(P_TailSway);
    const double tension = qBound(0.0, p(P_TailTension), 1.15);
    const double amp = sway * 0.44;
    const double baseA = -0.30 - 0.12 * curl + (m_bodyRot * M_PI / 180.0) * 0.25;

    double cumBend = 0.0;
    for (int i = 0; i < kTailN; ++i) {
        const double t = double(i) / double(kTailN - 1);
        cumBend += -curl * 0.145 * (0.35 + 0.95 * t);
        const double wave = amp * std::sin(m_tailPhase - i * 0.58) * (0.16 + 0.84 * t);
        const double ripple = sway * 0.07 * std::sin(m_tailPhase * 2.0 - i * 0.93 + 0.6) * t;
        double target = baseA + cumBend + wave + ripple;
        target = qBound(-2.75, target, 1.0);
        const double k = (64.0 + 112.0 * tension) * (1.0 - 0.34 * t) *
                         (0.85 + 0.30 * qMin(sway, 1.0));
        const double zeta = 0.72 + 0.20 * qMin(tension, 1.0);
        const double c = 2.0 * zeta * std::sqrt(k);
        m_tailAngles[i].target = target;
        m_tailAngles[i].step(dt, k, c);
    }

    m_tailPts.clear();
    m_tailW.clear();
    const QPointF anchor = bodyMap(QPointF(338.0, 436.0));
    m_tailPts.reserve(kTailN + 1);
    m_tailW.reserve(kTailN + 1);
    m_tailPts.append(anchor);
    m_tailW.append(27.0);
    QPointF cur = anchor;
    for (int i = 0; i < kTailN; ++i) {
        const double len = 17.5 + 0.42 * i;
        cur += QPointF(std::cos(m_tailAngles[i].value) * len, std::sin(m_tailAngles[i].value) * len);
        m_tailPts.append(cur);
        const double t = double(i + 1) / double(kTailN);
        m_tailW.append(lerp(27.0, 15.0, smooth01(t)));
    }
}

void CatRig::buildHitShapes()
{
    QVariantList shapes;
    auto addEllipse = [&shapes](double cx, double cy, double rx, double ry, double angle) {
        QVariantMap m;
        m.insert(QStringLiteral("kind"), QStringLiteral("ellipse"));
        m.insert(QStringLiteral("cx"), cx);
        m.insert(QStringLiteral("cy"), cy);
        m.insert(QStringLiteral("rx"), rx);
        m.insert(QStringLiteral("ry"), ry);
        m.insert(QStringLiteral("angle"), angle);
        shapes.append(m);
    };

    // torso + front paws (body local -> rig coords)
    const QPointF torso = bodyMap(QPointF(kCx, 404.0));
    addEllipse(torso.x(), torso.y(), 120.0 * m_bodySx, 102.0 * m_bodySy, m_bodyRot);
    const QPointF pawL = bodyMap(QPointF(238.0, 487.0));
    const QPointF pawR = bodyMap(QPointF(302.0, 487.0));
    addEllipse(pawL.x(), pawL.y(), 28.0 * m_bodySx, 21.0 * m_bodySy, m_bodyRot);
    addEllipse(pawR.x(), pawR.y(), 28.0 * m_bodySx, 21.0 * m_bodySy, m_bodyRot);

    // head + cheek tufts
    const QPointF head = headMap(QPointF(270.0, 212.0));
    addEllipse(head.x(), head.y(), 124.0 * m_headScale, 90.0 * m_headScale, m_headRot);

    // ears
    for (int side = 0; side < 2; ++side) {
        const QPointF base(m_earBase[side].x() + m_earOffX[side], m_earBase[side].y() + m_earOffY[side]);
        const QPointF cLocal = base + rotateDeg(QPointF(0.0, -46.0 * m_earSy[side]), m_earRot[side]);
        const QPointF c = headMap(cLocal);
        addEllipse(c.x(), c.y(), 24.0 * m_earSx[side] * m_headScale, 46.0 * m_earSy[side] * m_headScale,
                   m_earRot[side] + m_headRot);
    }

    // tail segments
    for (int i = 1; i < m_tailPts.size(); ++i) {
        const double r = m_tailW.at(i) * 0.5 + 5.0;
        addEllipse(m_tailPts.at(i).x(), m_tailPts.at(i).y(), r, r, 0.0);
    }

    m_hitShapes = shapes;
}

void CatRig::triggerPop(double strength)
{
    m_pop.kick(-13.0 * strength);
    m_earKick[0].kick(-90.0 * strength);
    m_earKick[1].kick(90.0 * strength);
    for (int i = kTailN - 3; i < kTailN; ++i)
        m_tailAngles[i].kick(strength * 1.2 * (m_rng.bounded(2) ? 1.0 : -1.0));
}

void CatRig::triggerPoke(double strength)
{
    strength = qBound(0.3, strength, 1.5);
    triggerPop(0.9 * strength);
    const int side = m_rng.bounded(2);
    m_earKick[side].kick((side == 0 ? -1.0 : 1.0) * (150.0 + 90.0 * m_rng.generateDouble()) * strength);
    const double dir = m_rng.bounded(2) ? 1.0 : -1.0;
    for (int j = 0; j < 4; ++j) {
        const int idx = kTailN - 1 - j;
        m_tailAngles[idx].kick(dir * (1.0 + 1.1 * j) * strength);
    }
    if (p(P_FxAnger) > 0.45) {
        triggerRoar(0.8 + 0.25 * strength);
    } else if (p(P_FxSparkle) > 0.6) {
        m_pop.kick(-3.0 * strength);
    }
}

void CatRig::triggerModeJolt()
{
    // Decide from the *target* mood (springs may still be travelling from the old mode).
    const double angerT = m_spring[P_FxAnger].target;
    const double puffT = m_spring[P_BodyPuff].target;
    const double curlT = m_spring[P_TailCurl].target;
    const double sparkleT = m_spring[P_FxSparkle].target;
    const double strength = 0.65 + 0.45 * angerT + 0.22 * std::fabs(puffT);
    triggerPop(strength);
    const double dir = angerT > 0.5 ? (m_rng.bounded(2) ? 1.0 : -1.0)
                                    : (curlT > 0.6 ? -1.0 : 1.0);
    for (int j = 0; j < 5; ++j) {
        const int idx = kTailN - 1 - j;
        m_tailAngles[idx].kick(dir * (0.7 + 0.6 * j) * (0.7 + 0.5 * strength));
    }
    m_earKick[0].kick(-150.0 * strength);
    m_earKick[1].kick(150.0 * strength);
    if (angerT > 0.55) {
        m_roarActive = true;
        m_roarT = 0.0;
        m_roarStrength = 0.80 + 0.22 * angerT;
        m_roarDur = 0.56 + 0.10 * m_roarStrength;
    }
    if (sparkleT > 0.55)
        m_pop.kick(-2.2);
    m_earTwitchWait = 1.8 + 1.5 * m_rng.generateDouble();
    m_idleYawnWait = 9.0 + 8.0 * m_rng.generateDouble();
}

void CatRig::triggerRoar(double strength)
{
    if (p(P_FxAnger) < 0.35)
        return;
    strength = qBound(0.35, strength, 1.35);
    m_roarActive = true;
    m_roarT = 0.0;
    m_roarStrength = strength;
    m_roarDur = 0.52 + 0.10 * strength;
    m_pop.kick(-8.5 * strength);
    const double dir = m_rng.bounded(2) ? 1.0 : -1.0;
    for (int j = 0; j < 6; ++j) {
        const int idx = kTailN - 1 - j;
        m_tailAngles[idx].kick(dir * (1.2 + 0.65 * j) * strength);
    }
    m_earKick[0].kick(-70.0 * strength);
    m_earKick[1].kick(70.0 * strength);
}

void CatRig::triggerYawn()
{
    if (m_yawnActive)
        return;
    m_yawnActive = true;
    m_yawnT = 0.0;
    m_yawnDur = 2.0;
}

void CatRig::triggerStretch()
{
    if (m_stretchActive)
        return;
    m_stretchActive = true;
    m_stretchT = 0.0;
    m_stretchDur = 1.6;
}

void CatRig::triggerEarTwitch(int which)
{
    bool left = false, right = false;
    if (which <= 0) {
        const int r = m_rng.bounded(4);
        left = (r != 2);
        right = (r != 1);
    } else if (which == 1) {
        left = true;
    } else if (which == 2) {
        right = true;
    } else {
        left = right = true;
    }
    const double mag = 150.0 + 90.0 * m_rng.generateDouble();
    if (left)
        m_earKick[0].kick(-mag);
    if (right)
        m_earKick[1].kick(mag * (0.8 + 0.3 * m_rng.generateDouble()));
}

void CatRig::triggerTailFlick(double direction)
{
    const double d = direction >= 0.0 ? 1.0 : -1.0;
    for (int j = 0; j < 4; ++j) {
        const int idx = kTailN - 1 - j;
        m_tailAngles[idx].kick(d * (0.8 + 1.05 * j));
    }
    m_flickPulse.kick(d * 5.0);
}

} // namespace catpet
