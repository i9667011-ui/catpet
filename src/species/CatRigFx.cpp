#include "CatRig.h"

#include <QPainter>
#include <cmath>

namespace catpet {

namespace {

const QColor kInk("#1c1b19");
const QColor kInk2("#313130");
const QColor kSlate("#42413E");
const QColor kSlate2("#565550");
const QColor kTaupe("#837C6C");
const QColor kTaupe2("#938A77");
const QColor kSand("#B4A68C");
const QColor kSand2("#CABA9C");
const QColor kCream("#EAD6B3");
const QColor kCreamHi("#f0e4c5");
const QColor kCreamHi2("#fbf1c7");
const QColor kGold("#f7df97");
const QColor kOliveGold("#c2a571");

QColor withAlpha(QColor c, double a)
{
    c.setAlphaF(qBound(0.0, a, 1.0));
    return c;
}

QColor mixColor(const QColor &a, const QColor &b, double t)
{
    t = qBound(0.0, t, 1.0);
    return QColor(int(a.red() + (b.red() - a.red()) * t), int(a.green() + (b.green() - a.green()) * t),
                  int(a.blue() + (b.blue() - a.blue()) * t));
}

inline double smooth01(double x)
{
    x = qBound(0.0, x, 1.0);
    return x * x * (3.0 - 2.0 * x);
}

QPointF catmullRom(QPointF p0, QPointF p1, QPointF p2, QPointF p3, double t)
{
    const double t2 = t * t, t3 = t2 * t;
    return 0.5 * ((2.0 * p1) + (-p0 + p2) * t + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2 +
                  (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3);
}

struct DenseRibbon {
    QVector<QPointF> c;
    QVector<QPointF> n;
    QVector<double> w;
    QVector<double> t;
};

DenseRibbon buildDense(const QVector<QPointF> &pts, const QVector<double> &widths)
{
    DenseRibbon d;
    const int n = pts.size();
    if (n < 2)
        return d;
    const int S = 4;
    for (int i = 0; i < n - 1; ++i) {
        const QPointF p0 = pts.at(qMax(i - 1, 0));
        const QPointF p1 = pts.at(i);
        const QPointF p2 = pts.at(i + 1);
        const QPointF p3 = pts.at(qMin(i + 2, n - 1));
        for (int s = 0; s < S; ++s) {
            const double u = double(s) / double(S);
            d.c.append(catmullRom(p0, p1, p2, p3, u));
            d.w.append(widths.at(i) + (widths.at(i + 1) - widths.at(i)) * u);
            d.t.append((i + u) / double(n - 1));
        }
    }
    d.c.append(pts.last());
    d.w.append(widths.last());
    d.t.append(1.0);

    // slightly extruded, tapered tip for a soft plume instead of a cut end
    QPointF tangent = d.c.last() - d.c.at(d.c.size() - 2);
    const double len = std::hypot(tangent.x(), tangent.y());
    if (len > 0.001)
        tangent /= len;
    const QPointF tipBase = d.c.last();
    const double tipW = d.w.last();
    for (int e = 1; e <= 3; ++e) {
        const double u = double(e) / 3.0;
        d.c.append(tipBase + tangent * (tipW * 0.52 * u));
        d.w.append(tipW * (1.0 - 0.38 * u));
        d.t.append(1.0 + 0.02 * u);
    }

    const int m = d.c.size();
    d.n.resize(m);
    for (int j = 0; j < m; ++j) {
        const QPointF a = d.c.at(qMax(j - 1, 0));
        const QPointF b = d.c.at(qMin(j + 1, m - 1));
        QPointF tan = b - a;
        const double l = std::hypot(tan.x(), tan.y());
        if (l > 0.0001)
            tan /= l;
        else
            tan = QPointF(1, 0);
        d.n[j] = QPointF(-tan.y(), tan.x());
    }
    return d;
}

QPainterPath ribbonFromDense(const DenseRibbon &d)
{
    QPainterPath path;
    const int m = d.c.size();
    if (m < 2)
        return path;
    QVector<QPointF> left(m), right(m);
    for (int i = 0; i < m; ++i) {
        const QPointF off = d.n.at(i) * (d.w.at(i) * 0.5);
        left[i] = d.c.at(i) + off;
        right[i] = d.c.at(i) - off;
    }
    path.moveTo(left.first());
    for (int i = 1; i < m; ++i)
        path.lineTo(left.at(i));
    // round tip cap
    const QPointF tan = QPointF(d.n.last().y(), -d.n.last().x());
    const QPointF cap = d.c.last() + tan * (d.w.last() * 0.55);
    path.quadTo(cap, right.last());
    for (int i = m - 2; i >= 0; --i)
        path.lineTo(right.at(i));
    path.closeSubpath();
    return path;
}

void drawCloudShape(QPainter *p, QPointF pos, double scale, double rotation, const QColor &fill,
                    double alpha, const QColor &line, double lineW)
{
    if (alpha <= 0.015)
        return;
    p->save();
    p->translate(pos);
    p->rotate(rotation);
    p->scale(scale, scale);
    const QPainterPath cloud = CatRig::cloudPath();
    p->setPen(QPen(withAlpha(line, qMin(1.0, alpha * 1.1)), lineW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->setBrush(withAlpha(fill, alpha));
    p->drawPath(cloud);
    p->setPen(QPen(withAlpha(kInk2, alpha * 0.42), 2.0, Qt::SolidLine, Qt::RoundCap));
    p->drawLine(QPointF(-8, 1), QPointF(-1, -5));
    p->drawLine(QPointF(1, 3), QPointF(8, -3));
    p->restore();
}

} // namespace

QPainterPath CatRig::tailRibbon(const QVector<QPointF> &pts, const QVector<double> &widths) const
{
    return ribbonFromDense(buildDense(pts, widths));
}

void CatRig::drawTailBack(QPainter *pr)
{
    const QVector<QPointF> pts = tailPoints();
    const QVector<double> widths = tailWidths();
    if (pts.size() < 2)
        return;
    const DenseRibbon d = buildDense(pts, widths);
    const QPainterPath ribbon = ribbonFromDense(d);
    const int m = d.c.size();

    pr->save();
    pr->setPen(Qt::NoPen);
    pr->setBrush(kSand);
    pr->drawPath(ribbon);

    pr->save();
    pr->setClipPath(ribbon);

    // soft underside shading following the centerline
    QPainterPath shade;
    shade.moveTo(d.c.first() + QPointF(0, 5));
    for (int i = 1; i < m; ++i) {
        const QPointF pp = d.c.at(i) + QPointF(0, 5) + d.n.at(i) * 2.0;
        shade.lineTo(pp);
    }
    pr->setBrush(Qt::NoBrush);
    pr->setPen(QPen(withAlpha(kTaupe2, 0.68), 11.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    pr->drawPath(shade);

    QPainterPath lightLine;
    for (int i = 0; i < m; ++i) {
        const QPointF pp = d.c.at(i) - d.n.at(i) * (d.w.at(i) * 0.22);
        if (i == 0)
            lightLine.moveTo(pp);
        else
            lightLine.lineTo(pp);
    }
    pr->setPen(QPen(withAlpha(kSand2, 0.85), 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    pr->drawPath(lightLine);

    // cream tail tip
    const double tipStart = 0.86;
    int tipIdx = m - 1;
    for (int i = 0; i < m; ++i) {
        if (d.t.at(i) >= tipStart) {
            tipIdx = i;
            break;
        }
    }
    QPainterPath tip;
    const QPointF off0 = d.n.at(tipIdx) * (d.w.at(tipIdx) * 0.5 + 2.0);
    tip.moveTo(d.c.at(tipIdx) + off0);
    for (int i = tipIdx + 1; i < m; ++i)
        tip.lineTo(d.c.at(i) + d.n.at(i) * (d.w.at(i) * 0.5 + 2.0));
    // rough furry boundary back across the tip
    const double cutLen = d.w.at(tipIdx) * 0.52;
    tip.lineTo(d.c.at(tipIdx) + QPointF(cutLen * 0.35, -cutLen * 0.2));
    tip.lineTo(d.c.at(tipIdx) + QPointF(0, cutLen * 0.25));
    tip.lineTo(d.c.at(tipIdx) + QPointF(-cutLen * 0.35, -cutLen * 0.18));
    tip.lineTo(d.c.at(tipIdx) + QPointF(0, cutLen * 0.8));
    tip.lineTo(d.c.at(tipIdx) - off0);
    for (int i = tipIdx + 1; i < m; ++i)
        tip.lineTo(d.c.at(i) - d.n.at(i) * (d.w.at(i) * 0.5 + 2.0));
    tip.closeSubpath();
    pr->setPen(Qt::NoPen);
    pr->setBrush(kCream);
    pr->drawPath(tip);

    // tabby rings
    const QVector<double> ringT = {0.18, 0.32, 0.46, 0.60, 0.73};
    pr->setPen(QPen(kSlate, 10.0, Qt::SolidLine, Qt::RoundCap));
    for (int r = 0; r < ringT.size(); ++r) {
        int idx = 0;
        double best = 10.0;
        for (int i = 0; i < m; ++i) {
            const double diff = std::abs(d.t.at(i) - ringT.at(r));
            if (diff < best) {
                best = diff;
                idx = i;
            }
        }
        const QPointF a = d.c.at(idx) + d.n.at(idx) * (d.w.at(idx) * 0.62) -
                          QPointF(0, 2.0) * (r % 2 == 0 ? 1.0 : -0.7);
        const QPointF b = d.c.at(idx) - d.n.at(idx) * (d.w.at(idx) * 0.62) +
                          QPointF(0, 2.0) * (r % 2 == 0 ? 1.0 : -0.7);
        pr->drawLine(a, b);
    }

    // a few warm hatch lines on the underside
    for (int k = 0; k < 6; ++k) {
        const int idx = 12 + k * 5;
        if (idx >= m - 5)
            break;
        const QPointF base = d.c.at(idx) + d.n.at(idx) * (d.w.at(idx) * 0.20);
        pr->setPen(QPen(withAlpha(kInk2, 0.34), 1.8, Qt::SolidLine, Qt::RoundCap));
        pr->drawLine(base, base + d.n.at(idx) * 7.0 + QPointF(2.0, 2.5));
    }
    pr->restore();

    pr->setBrush(Qt::NoBrush);
    pr->setPen(QPen(kInk, 5.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    pr->drawPath(ribbon);
    pr->restore();
}

QPainterPath CatRig::cloudPath()
{
    QPainterPath p;
    p.moveTo(-17, 8);
    p.cubicTo(-27, 8, -29, -3, -19, -6);
    p.cubicTo(-21, -15, -9, -20, -2, -14);
    p.cubicTo(3, -23, 16, -21, 17, -10);
    p.cubicTo(27, -12, 31, -2, 25, 5);
    p.cubicTo(22, 9, 15, 10, 8, 8);
    p.cubicTo(4, 14, -6, 14, -10, 9);
    p.cubicTo(-13, 10, -15, 9, -17, 8);
    p.closeSubpath();
    return p;
}

QPainterPath CatRig::fourPointStar(double r, double pinch)
{
    QPainterPath p;
    p.moveTo(0, -r);
    p.quadTo(r * pinch, -r * pinch, r, 0);
    p.quadTo(r * pinch, r * pinch, 0, r);
    p.quadTo(-r * pinch, r * pinch, -r, 0);
    p.quadTo(-r * pinch, -r * pinch, 0, -r);
    p.closeSubpath();
    return p;
}

QPainterPath CatRig::heartPath()
{
    QPainterPath p;
    p.moveTo(0, 7);
    p.cubicTo(-11, -1, -13, -10, -6, -11.5);
    p.cubicTo(-2, -12.2, 0, -9, 0, -7);
    p.cubicTo(0, -9, 2, -12.2, 6, -11.5);
    p.cubicTo(13, -10, 11, -1, 0, 7);
    p.closeSubpath();
    return p;
}

QPainterPath CatRig::rotatedPath(const QPainterPath &path, double deg)
{
    QTransform t;
    t.rotate(deg);
    return t.map(path);
}

void CatRig::drawAngerMark(QPainter *pr, double anger)
{
    const double vis = smooth01((anger - 0.06) / 0.32);
    if (vis <= 0.02)
        return;
    const double pulse = 0.5 + 0.5 * std::sin(m_time * 6.4);
    const double scale = (0.95 + 0.12 * pulse + 0.10 * m_roarEnv) * vis;
    const QPointF anchor = headMap(QPointF(360.0, 106.0)) + QPointF(0.0, -4.0 - 3.0 * pulse);
    const QColor accent = m_accentCur;

    pr->save();
    pr->translate(anchor);
    pr->rotate(std::sin(m_time * 3.0) * 5.0 + m_headRot * 0.25);
    pr->scale(scale, scale);

    QPainterPath lobe;
    lobe.moveTo(3.5, -3.0);
    lobe.cubicTo(7.0, -14.0, 14.0, -22.0, 27.5, -27.0);
    lobe.cubicTo(26.0, -16.0, 20.0, -8.0, 10.0, -3.0);
    lobe.closeSubpath();
    for (int k = 0; k < 4; ++k) {
        const QPainterPath lp = rotatedPath(lobe, 90.0 * k);
        pr->setPen(QPen(kInk, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        pr->setBrush(accent);
        pr->drawPath(lp);
        pr->setPen(QPen(withAlpha(kCreamHi, 0.6), 1.8, Qt::SolidLine, Qt::RoundCap));
        pr->setBrush(Qt::NoBrush);
        pr->drawLine(QPointF(11, -9), QPointF(18, -16));
    }
    // small manga action ticks
    pr->setPen(QPen(accent, 3.0, Qt::SolidLine, Qt::RoundCap));
    const double tick = 6.0 + 4.0 * pulse;
    pr->drawLine(QPointF(-34, -26), QPointF(-31 - tick, -31 - tick));
    pr->drawLine(QPointF(-40, -10), QPointF(-43 - tick, -11));
    pr->restore();
}

void CatRig::drawSteam(QPainter *pr, double anger, double roar)
{
    const double intensity = smooth01((anger - 0.05) / 0.45);
    if (intensity <= 0.02 && roar <= 0.02)
        return;
    const QColor puffFill = mixColor(kCreamHi, kCream, 0.35);

    // gentle continuous puffs while angry
    if (intensity > 0.02) {
        for (int side = 0; side < 2; ++side) {
            for (int stream = 0; stream < 2; ++stream) {
                const double period = 2.3 - 0.35 * stream;
                double u = std::fmod(m_time / period + (side == 0 ? 0.0 : 0.37) + stream * 0.43, 1.0);
                const double alpha = smooth01(u / 0.16) * (1.0 - smooth01((u - 0.5) / 0.5)) *
                                     intensity * (0.80 - 0.16 * stream);
                if (alpha <= 0.02)
                    continue;
                const QPointF base = headMap(QPointF(side == 0 ? 178.0 : 362.0, 146.0));
                const double sx = side == 0 ? -1.0 : 1.0;
                const QPointF pos = base + QPointF(sx * (14.0 + 22.0 * u + stream * 8.0),
                                                   -6.0 - 38.0 * u + std::sin(u * 6.5 + stream) * 4.0);
                const double sc = (0.42 + 0.42 * u) * (stream == 0 ? 1.0 : 0.76);
                drawCloudShape(pr, pos, sc, sx * (10.0 + 12.0 * u) + 6.0 * std::sin(m_time * 2.0 + stream),
                               puffFill, alpha, kInk, 3.4);
            }
        }
    }

    // sharper, rust-tinted burst for a roar / hiss
    if (roar > 0.02) {
        const double u = qBound(0.0, m_roarT / qMax(0.1, m_roarDur), 1.0);
        for (int side = 0; side < 2; ++side) {
            for (int j = 0; j < 2; ++j) {
                const double uu = qBound(0.0, u * (1.08 + 0.10 * j) + j * 0.14, 1.0);
                const double alpha = qBound(0.0, roar * (1.0 - smooth01((uu - 0.52) / 0.48)) *
                                                     smooth01(uu / 0.08) * 1.15, 1.0);
                if (alpha <= 0.02)
                    continue;
                const QPointF base = headMap(QPointF(side == 0 ? 184.0 : 356.0, 150.0));
                const double sx = side == 0 ? -1.0 : 1.0;
                const QPointF pos = base + QPointF(sx * (16.0 + 50.0 * uu + 9.0 * j),
                                                   -6.0 - 46.0 * uu - 7.0 * j);
                const double sc = 0.42 + 0.50 * uu;
                drawCloudShape(pr, pos, sc, sx * (18.0 + 28.0 * uu) + 8.0 * std::sin(uu * 9.0 + j),
                               mixColor(accentColorForFx(), kCreamHi, 0.42), alpha, kInk, 3.4);
            }
        }
        // short blast ticks
        pr->save();
        pr->setPen(QPen(withAlpha(m_accentCur, roar * 0.9), 3.2, Qt::SolidLine, Qt::RoundCap));
        const QPointF top = headMap(QPointF(270.0, 118.0));
        for (int s = 0; s < 2; ++s) {
            const double sx = s == 0 ? -1.0 : 1.0;
            pr->drawLine(top + QPointF(sx * 82.0, 20.0), top + QPointF(sx * (98.0 + 14.0 * u), 4.0 - 20.0 * u));
            pr->drawLine(top + QPointF(sx * 72.0, -2.0), top + QPointF(sx * (86.0 + 8.0 * u), -20.0 - 16.0 * u));
        }
        pr->restore();
    }
}

QColor CatRig::accentColorForFx() const
{
    return m_accentCur;
}

void CatRig::drawSparkles(QPainter *pr, double sparkle)
{
    const double intensity = smooth01((sparkle - 0.04) / 0.55);
    if (intensity <= 0.02)
        return;
    const QColor warm = mixColor(kGold, m_accentCur, 0.42);
    const QColor heartCol = mixColor(kGold, m_accentCur, 0.28);

    struct SparkDef { double x, y, r, phase; };
    static const SparkDef defs[] = {
        {176, 128, 9.5, 0.0}, {366, 112, 11.0, 1.4}, {402, 184, 7.5, 2.6},
        {143, 196, 8.5, 3.5}, {320, 94, 6.2, 4.3}, {212, 98, 5.6, 5.1}};
    for (const SparkDef &sd : defs) {
        const double bob = std::sin(m_time * 0.9 + sd.phase) * 4.0;
        const double localX = sd.x + std::cos(m_time * 0.6 + sd.phase) * 3.5;
        const QPointF pos = headMap(QPointF(localX, sd.y + bob));
        const double twinkle = 0.5 + 0.5 * std::sin(m_time * 2.1 + sd.phase * 1.7);
        const double alpha = intensity * (0.36 + 0.64 * twinkle);
        const double r = sd.r * (0.68 + 0.36 * twinkle) * (0.72 + 0.38 * intensity);
        pr->save();
        pr->translate(pos);
        pr->rotate(std::sin(m_time * 0.8 + sd.phase) * 9.0);
        pr->setPen(QPen(withAlpha(kInk, alpha * 0.92), 2.1, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        pr->setBrush(withAlpha(warm, alpha));
        pr->drawPath(fourPointStar(r, 0.2));
        pr->setPen(Qt::NoPen);
        pr->setBrush(withAlpha(kCreamHi2, alpha * 0.92));
        pr->drawPath(fourPointStar(r * 0.36, 0.22));
        pr->restore();
    }

    // drifting little hearts
    const struct { double x, y; } hearts[] = {{196, 128}, {350, 142}, {160, 232}};
    for (int k = 0; k < 3; ++k) {
        const double u = std::fmod(m_time / 4.4 + k * 0.31, 1.0);
        const double alpha = intensity * smooth01(u / 0.14) * (1.0 - smooth01((u - 0.52) / 0.48));
        if (alpha <= 0.02)
            continue;
        const QPointF base = headMap(QPointF(hearts[k].x, hearts[k].y));
        const QPointF pos = base + QPointF(std::sin(u * 6.0 + k * 1.9) * 13.0, -u * 36.0 - 4.0);
        const double sc = (1.02 + 0.24 * std::sin(u * 5.0 + k)) * (0.76 + 0.24 * intensity);
        pr->save();
        pr->translate(pos);
        pr->rotate(std::sin(u * 4.2 + k) * 10.0);
        pr->scale(sc, sc);
        pr->setPen(QPen(withAlpha(kInk, alpha * 0.95), 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        pr->setBrush(withAlpha(heartCol, alpha));
        pr->drawPath(heartPath());
        pr->setPen(QPen(withAlpha(kCreamHi2, alpha * 0.85), 1.8, Qt::SolidLine, Qt::RoundCap));
        pr->drawLine(QPointF(-5.5, -5.5), QPointF(-3.0, -7.5));
        pr->restore();
    }
}

void CatRig::drawFocusFx(QPainter *pr, double focus)
{
    const double intensity = smooth01((focus - 0.04) / 0.55);
    if (intensity <= 0.02)
        return;
    const double pulse = 0.5 + 0.5 * std::sin(m_time * 4.6);
    const QColor accent = m_accentCur;
    const QColor glint = mixColor(kGold, accent, 0.4);

    // sharp little glints at the outer eye corners
    const QPointF eyeL = headMap(QPointF(188.0, 191.0));
    const QPointF eyeR = headMap(QPointF(352.0, 191.0));
    for (int s = 0; s < 2; ++s) {
        const QPointF pos = s == 0 ? eyeL : eyeR;
        const double r = (5.8 + 2.4 * pulse) * intensity;
        pr->save();
        pr->translate(pos);
        pr->rotate(s == 0 ? -14.0 : 14.0);
        pr->setPen(QPen(withAlpha(kInk, 0.9 * intensity), 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        pr->setBrush(withAlpha(glint, 0.95 * intensity));
        pr->drawPath(fourPointStar(r, 0.17));
        pr->setPen(Qt::NoPen);
        pr->setBrush(withAlpha(kCreamHi2, 0.9 * intensity));
        pr->drawPath(fourPointStar(r * 0.34, 0.2));
        pr->restore();
    }

    // lean-in speed ticks beside the shoulders
    pr->save();
    pr->setPen(QPen(withAlpha(accent, (0.50 + 0.30 * pulse) * intensity), 3.0, Qt::SolidLine, Qt::RoundCap));
    const QPointF l1 = bodyMap(QPointF(124.0, 356.0));
    const QPointF l2 = bodyMap(QPointF(132.0, 382.0));
    const QPointF r1 = bodyMap(QPointF(416.0, 346.0));
    const QPointF r2 = bodyMap(QPointF(408.0, 372.0));
    const double wiggle = 3.0 * std::sin(m_time * 3.3);
    pr->drawLine(l1 + QPointF(-wiggle, 0), l1 + QPointF(-16.0 - 8.0 * pulse, 2.0));
    pr->drawLine(l2 + QPointF(-wiggle, 0), l2 + QPointF(-9.0 - 6.0 * pulse, 1.0));
    pr->drawLine(r1 + QPointF(wiggle, 0), r1 + QPointF(18.0 + 8.0 * pulse, -2.0));
    pr->drawLine(r2 + QPointF(wiggle, 0), r2 + QPointF(10.0 + 6.0 * pulse, -1.0));
    pr->restore();

    // crisp alert tail-tip ticks
    if (m_tailPts.size() >= 3) {
        const QPointF tip = m_tailPts.last();
        QPointF tan = tip - m_tailPts.at(m_tailPts.size() - 2);
        const double l = std::hypot(tan.x(), tan.y());
        if (l > 0.001)
            tan /= l;
        const QPointF nor(-tan.y(), tan.x());
        const double energy = qBound(0.0, m_flickEnergy * 1.7 + std::abs(m_flickPulse.value) * 0.09, 1.0);
        const double baseLen = 7.0 + 11.0 * energy;
        pr->save();
        pr->setPen(QPen(withAlpha(accent, (0.40 + 0.55 * energy) * intensity), 3.0, Qt::SolidLine, Qt::RoundCap));
        for (int s = -1; s <= 1; s += 2) {
            const QPointF from = tip + tan * (4.0 + 2.0 * energy) + nor * (10.0 * s);
            pr->drawLine(from, from + tan * (baseLen * (s > 0 ? 0.8 : 1.0)));
        }
        if (energy > 0.25) {
            pr->translate(tip + tan * 16.0 + nor * 15.0);
            pr->setPen(QPen(withAlpha(kInk, 0.85 * intensity), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            pr->setBrush(withAlpha(glint, 0.95 * intensity));
            pr->drawPath(fourPointStar(4.5 + 4.0 * energy, 0.17));
        }
        pr->restore();
    }
}

void CatRig::drawEffects(QPainter *pr)
{
    const double anger = qBound(0.0, p(P_FxAnger), 1.0);
    const double sparkle = qBound(0.0, p(P_FxSparkle), 1.0);
    const double focus = qBound(0.0, p(P_FxFocus), 1.0);

    if (sparkle > 0.04)
        drawSparkles(pr, sparkle);
    if (focus > 0.04)
        drawFocusFx(pr, focus);
    if (anger > 0.04 || m_roarEnv > 0.02)
        drawSteam(pr, anger, m_roarEnv);
    if (anger > 0.04)
        drawAngerMark(pr, anger);
}

} // namespace catpet
