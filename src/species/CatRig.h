#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QPainterPath>
#include <QPointF>
#include <QQuickPaintedItem>
#include <QRandomGenerator>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

namespace catpet {

// "cat" species renderer. All cat visuals live here; the engine only feeds animation_state,
// accent color, gaze and mouth openness.
class CatRig : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QVariantMap animationState READ animationState WRITE setAnimationState NOTIFY animationStateChanged)
    Q_PROPERTY(QString accentColor READ accentColor WRITE setAccentColor NOTIFY accentColorChanged)
    Q_PROPERTY(double mouthOpen READ mouthOpen WRITE setMouthOpen NOTIFY mouthOpenChanged)
    Q_PROPERTY(double gazeX READ gazeX WRITE setGazeX NOTIFY gazeChanged)
    Q_PROPERTY(double gazeY READ gazeY WRITE setGazeY NOTIFY gazeChanged)
    Q_PROPERTY(double gazeStrength READ gazeStrength WRITE setGazeStrength NOTIFY gazeChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(bool standing READ standing WRITE setStanding NOTIFY standingChanged)
    Q_PROPERTY(double runSpeed READ runSpeed WRITE setRunSpeed NOTIFY runSpeedChanged)
    Q_PROPERTY(int facing READ facing WRITE setFacing NOTIFY facingChanged)
    Q_PROPERTY(QVariantList hitShapes READ hitShapes NOTIFY hitShapesChanged)

public:
    explicit CatRig(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    QVariantMap animationState() const { return m_state; }
    void setAnimationState(const QVariantMap &state);
    QString accentColor() const { return m_accentColor; }
    void setAccentColor(const QString &color);
    double mouthOpen() const { return m_mouthOpenProp; }
    void setMouthOpen(double open);
    double gazeX() const { return m_gazePropX; }
    void setGazeX(double x);
    double gazeY() const { return m_gazePropY; }
    void setGazeY(double y);
    double gazeStrength() const { return m_gazePropStrength; }
    void setGazeStrength(double s);
    bool active() const { return m_active; }
    void setActive(bool active);
    bool standing() const { return m_standing; }
    void setStanding(bool standing);
    double runSpeed() const { return m_runSpeed; }
    void setRunSpeed(double speed);
    int facing() const { return m_facing; }
    void setFacing(int facing);
    QVariantList hitShapes() const { return m_hitShapes; }

    // Snappy reaction triggers; all are spring impulses, never hard cuts.
    Q_INVOKABLE void triggerPop(double strength = 1.0);
    Q_INVOKABLE void triggerPoke(double strength = 1.0);
    Q_INVOKABLE void triggerModeJolt();
    Q_INVOKABLE void triggerRoar(double strength = 1.0);
    Q_INVOKABLE void triggerYawn();
    Q_INVOKABLE void triggerStretch();
    Q_INVOKABLE void triggerEarTwitch(int which = 0);
    Q_INVOKABLE void triggerTailFlick(double direction = 1.0);

    // shared vector motifs (also used by the FX helpers)
    static QPainterPath cloudPath();
    static QPainterPath fourPointStar(double r, double pinch = 0.2);
    static QPainterPath heartPath();
    static QPainterPath rotatedPath(const QPainterPath &path, double deg);

signals:
    void animationStateChanged();
    void accentColorChanged();
    void mouthOpenChanged();
    void gazeChanged();
    void activeChanged();
    void standingChanged();
    void runSpeedChanged();
    void facingChanged();
    void hitShapesChanged();

private:
    enum Param {
        P_TailSpeed, P_TailCurl, P_TailSway, P_TailTension,
        P_EarAngle, P_EarPin, P_EarPerk, P_EarTwitch,
        P_EyeOpen, P_EyeSquint, P_EyeSmile, P_EyeSharp, P_PupilSize,
        P_BrowAngle, P_BrowHeight, P_HeadTilt, P_HeadForward,
        P_BreathRate, P_BreathDepth, P_BodyPuff, P_BodyLean,
        P_Shake, P_Bounce, P_Purr, P_PawTap, P_Loaf, P_Stand,
        P_FxAnger, P_FxSparkle, P_FxFocus, P_WhiskerTension,
        P_Count
    };

    struct Spring {
        double value = 0.0;
        double target = 0.0;
        double velocity = 0.0;
        void step(double dt, double stiffness, double damping);
        void kick(double dv) { velocity += dv; }
    };

    // rig geometry
    static constexpr double kW = 600.0;
    static constexpr double kH = 520.0;
    static constexpr double kCx = 270.0;
    static constexpr double kGround = 504.0;
    static constexpr int kTailN = 11;

    void onTick();
    void advance(double dt);
    void updateTargets(bool snap);
    void computeTransforms();
    void computeTail(double dt);
    void buildHitShapes();
    double p(Param i) const { return m_spring[i].value; }

    // coordinate helpers (explicit so painting and hit shapes always agree)
    static QPointF rotateDeg(QPointF v, double deg);
    static QPointF mapPivot(QPointF pt, QPointF pivotRest, QPointF pivotWorld, double rotDeg,
                            double sx, double sy);
    QPointF bodyMap(QPointF pt) const;
    QPointF headMap(QPointF pt) const;

    // painting layers
    void drawTailBack(QPainter *pr);
    QPainterPath tailRibbon(const QVector<QPointF> &pts, const QVector<double> &widths) const;
    void drawTorso(QPainter *pr);
    void drawTorsoDetails(QPainter *pr, const QPainterPath &body);
    void drawChest(QPainter *pr, const QPainterPath &body);
    void drawLegsAndPaws(QPainter *pr);
    void drawHead(QPainter *pr);
    void drawEars(QPainter *pr);
    void drawEar(QPainter *pr, bool right);
    void drawSkull(QPainter *pr);
    void drawFace(QPainter *pr);
    void drawEye(QPainter *pr, QPointF center, bool right, double open, double crescent);
    void drawMouth(QPainter *pr, double open, double yawn, double smile, double snarl);
    void drawWhiskers(QPainter *pr);
    void drawEffects(QPainter *pr);
    void drawSteam(QPainter *pr, double anger, double roar);
    void drawAngerMark(QPainter *pr, double anger);
    void drawSparkles(QPainter *pr, double sparkle);
    void drawFocusFx(QPainter *pr, double focus);
    QColor accentColorForFx() const;

    QVector<QPointF> tailPoints() const { return m_tailPts; }
    QVector<double> tailWidths() const { return m_tailW; }

    // properties
    QVariantMap m_state;
    QString m_accentColor = QStringLiteral("#d4bd99");
    double m_mouthOpenProp = 0.0;
    double m_gazePropX = 0.0, m_gazePropY = 0.0, m_gazePropStrength = 0.0;
    bool m_active = true;
    bool m_standing = false;
    bool m_hasStandingOverride = false;
    double m_runSpeed = 0.0;
    double m_runPhase = 0.0;
    int m_facing = 1;

    // animation state
    QTimer m_timer;
    QElapsedTimer m_clock;
    QRandomGenerator m_rng;
    bool m_poseInit = false;
    Spring m_spring[P_Count];
    double m_k[P_Count]{};
    double m_c[P_Count]{};

    Spring m_pop;
    Spring m_earKick[2];
    Spring m_flickPulse;
    QColor m_accentTarget{QStringLiteral("#d4bd99")};
    QColor m_accentCur{QStringLiteral("#d4bd99")};

    double m_time = 0.0;
    double m_breathPhase = 0.0;
    double m_bouncePhase = 0.0;
    double m_purrPhase = 0.0;
    double m_tailPhase = 0.0;
    double m_pawPhase = 0.0;
    double m_gSX = 0.0, m_gSY = 0.0, m_gS = 0.0;

    // blink / idle life
    double m_blinkWait = 2.8;
    bool m_blinking = false;
    double m_blinkT = 0.0;
    double m_blinkDur = 0.2;
    double m_secondBlinkWait = -1.0;
    double m_earTwitchWait = 3.4;
    double m_flickWait = 2.4;
    double m_idleYawnWait = 15.0;
    double m_earTwitchRate = 0.35;

    // transient envelopes
    bool m_yawnActive = false;
    double m_yawnT = 0.0, m_yawnDur = 1.9, m_yawnEnv = 0.0;
    bool m_stretchActive = false;
    double m_stretchT = 0.0, m_stretchDur = 1.55, m_stretchEnv = 0.0;
    bool m_roarActive = false;
    double m_roarT = 0.0, m_roarDur = 0.55, m_roarEnv = 0.0, m_roarStrength = 1.0;

    // current derived transforms
    double m_bodyX = 0.0, m_bodyY = 0.0, m_bodyRot = 0.0, m_bodySx = 1.0, m_bodySy = 1.0;
    double m_breath = 0.0, m_bounceH = 0.0, m_shakeX = 0.0, m_shakeY = 0.0;
    QPointF m_neckW;
    double m_headDx = 0.0, m_headDy = 0.0, m_headRot = 0.0, m_headScale = 1.0;
    double m_earRot[2]{}, m_earOffX[2]{}, m_earOffY[2]{}, m_earSx[2]{1.0, 1.0}, m_earSy[2]{1.0, 1.0};
    QPointF m_earBase[2];
    double m_blinkCur = 0.0;
    double m_popCur = 0.0;

    // tail
    Spring m_tailAngles[kTailN];
    QVector<QPointF> m_tailPts;
    QVector<double> m_tailW;
    QVector<double> m_tailSampleT;
    QVector<QPointF> m_tailLastCenter;
    int m_tailSamples = 30;
    double m_flickEnergy = 0.0;

    int m_tickCount = 0;
    QVariantList m_hitShapes;
};

} // namespace catpet
