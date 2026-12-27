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
const QColor kRust("#c5564a");

QPen inkPen(double w, const QColor &c = kInk, Qt::PenCapStyle cap = Qt::RoundCap,
            Qt::PenJoinStyle join = Qt::RoundJoin)
{
    return QPen(c, w, Qt::SolidLine, cap, join);
}

QColor alpha(const QColor &c, double a)
{
    QColor out = c;
    out.setAlphaF(qBound(0.0, a, 1.0));
    return out;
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

QPainterPath earOuterPath()
{
    QPainterPath p;
    p.moveTo(-32, 8);
    p.cubicTo(-34, -14, -28, -48, -20, -80);
    p.cubicTo(-16, -95, -5, -98, 2, -86);
    p.cubicTo(18, -62, 30, -26, 36, 2);
    p.cubicTo(22, 10, -12, 12, -32, 8);
    p.closeSubpath();
    return p;
}

QPainterPath earInnerPath()
{
    QPainterPath p;
    p.moveTo(-21, 2);
    p.cubicTo(-22, -20, -16, -50, -10, -74);
    p.cubicTo(-7, -82, -3, -82, 0, -75);
    p.cubicTo(11, -54, 20, -26, 25, -1);
    p.cubicTo(14, 4, -8, 5, -21, 2);
    p.closeSubpath();
    return p;
}

QPainterPath skullPath()
{
    QPainterPath p;
    p.moveTo(270, 118);
    p.cubicTo(304, 118, 336, 128, 357, 153);
    p.cubicTo(372, 171, 379, 193, 381, 214);
    p.cubicTo(390, 218, 397, 223, 403, 231);
    p.cubicTo(394, 235, 388, 236, 381, 236);
    p.cubicTo(389, 247, 394, 258, 396, 270);
    p.cubicTo(385, 271, 377, 271, 369, 269);
    p.cubicTo(360, 287, 336, 300, 300, 305);
    p.cubicTo(286, 307, 278, 308, 270, 308);
    p.cubicTo(262, 308, 254, 307, 240, 305);
    p.cubicTo(204, 300, 180, 287, 171, 269);
    p.cubicTo(163, 271, 155, 271, 144, 270);
    p.cubicTo(146, 258, 151, 247, 159, 236);
    p.cubicTo(152, 236, 146, 235, 137, 231);
    p.cubicTo(143, 223, 150, 218, 159, 214);
    p.cubicTo(161, 193, 168, 171, 183, 153);
    p.cubicTo(204, 128, 236, 118, 270, 118);
    p.closeSubpath();
    return p;
}

QPainterPath blazePath()
{
    QPainterPath p;
    p.moveTo(270, 148);
    p.cubicTo(259, 162, 253, 181, 251, 199);
    p.cubicTo(244, 223, 230, 235, 214, 236);
    p.cubicTo(190, 236, 169, 228, 152, 220);
    p.cubicTo(147, 246, 158, 277, 186, 293);
    p.cubicTo(214, 307, 242, 311, 270, 311);
    p.cubicTo(298, 311, 326, 307, 354, 293);
    p.cubicTo(382, 277, 393, 246, 388, 220);
    p.cubicTo(371, 228, 350, 236, 326, 236);
    p.cubicTo(310, 235, 296, 223, 289, 199);
    p.cubicTo(287, 181, 281, 162, 270, 148);
    p.closeSubpath();
    return p;
}

} // namespace

void CatRig::drawHead(QPainter *pr)
{
    pr->save();
    pr->translate(m_neckW.x() + m_headDx, m_neckW.y() + m_headDy);
    pr->rotate(m_headRot);
    pr->scale(m_headScale, m_headScale);
    pr->translate(-kCx, -286.0);

    drawEars(pr);
    drawSkull(pr);
    drawFace(pr);

    pr->restore();
}

void CatRig::drawEars(QPainter *pr)
{
    drawEar(pr, false);
    drawEar(pr, true);
}

void CatRig::drawEar(QPainter *pr, bool right)
{
    const int i = right ? 1 : 0;
    const QPainterPath outer = earOuterPath();
    const QPainterPath inner = earInnerPath();

    pr->save();
    pr->translate(m_earBase[i].x() + m_earOffX[i], m_earBase[i].y() + m_earOffY[i]);
    pr->rotate(m_earRot[i]);
    pr->scale(m_earSx[i], m_earSy[i]);
    if (right)
        pr->scale(-1.0, 1.0);

    pr->setPen(Qt::NoPen);
    pr->setBrush(kSand2);
    pr->drawPath(outer);

    pr->save();
    pr->setClipPath(outer);
    pr->setBrush(kTaupe2);
    pr->drawPath(inner);
    pr->save();
    pr->setClipPath(inner);
    pr->setBrush(kTaupe);
    pr->drawEllipse(QPointF(-3.0, -2.0), 23.0, 34.0);
    pr->setBrush(alpha(kSand2, 0.55));
    pr->drawEllipse(QPointF(-7.0, -30.0), 12.0, 40.0);
    // cream inner-ear wisps
    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(2.8, alpha(kCreamHi, 0.95)));
    {
        QPainterPath w1; w1.moveTo(-13, 0); w1.cubicTo(-14, -12, -11, -24, -8, -34);
        QPainterPath w2; w2.moveTo(-3, 2); w2.cubicTo(-4, -12, -2, -25, 2, -37);
        QPainterPath w3; w3.moveTo(8, 2); w3.cubicTo(8, -10, 11, -20, 15, -27);
        pr->drawPath(w1); pr->drawPath(w2); pr->drawPath(w3);
    }
    pr->setPen(inkPen(1.8, alpha(kInk, 0.34)));
    pr->drawLine(QPointF(12, -8), QPointF(21, -2));
    pr->drawLine(QPointF(9, -20), QPointF(18, -14));
    pr->restore();
    pr->restore();

    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(2.5, alpha(kInk, 0.82)));
    pr->drawPath(inner);
    pr->setPen(inkPen(5.0));
    pr->drawPath(outer);
    pr->restore();
}

void CatRig::drawSkull(QPainter *pr)
{
    const QPainterPath skull = skullPath();
    const QPainterPath blaze = blazePath();

    pr->save();
    pr->setPen(Qt::NoPen);
    pr->setBrush(kSand2);
    pr->drawPath(skull);

    pr->save();
    pr->setClipPath(skull);

    // right-side shadow mass
    {
        QPainterPath shadow;
        shadow.moveTo(350, 144);
        shadow.cubicTo(372, 174, 379, 204, 382, 230);
        shadow.cubicTo(388, 256, 378, 284, 356, 296);
        shadow.cubicTo(364, 272, 366, 244, 362, 214);
        shadow.cubicTo(358, 188, 350, 164, 336, 144);
        shadow.closeSubpath();
        pr->setBrush(kTaupe2);
        pr->drawPath(shadow);
    }
    {
        QPainterPath shadow;
        shadow.moveTo(163, 257);
        shadow.cubicTo(175, 283, 206, 298, 242, 302);
        shadow.cubicTo(212, 307, 178, 296, 162, 272);
        shadow.closeSubpath();
        pr->setBrush(alpha(kTaupe2, 0.62));
        pr->drawPath(shadow);
    }
    // forehead highlight
    {
        QPainterPath light;
        light.moveTo(208, 142);
        light.cubicTo(232, 126, 266, 120, 298, 125);
        light.cubicTo(276, 131, 250, 139, 230, 154);
        light.cubicTo(222, 149, 214, 145, 208, 142);
        light.closeSubpath();
        pr->setBrush(alpha(kCreamHi, 0.34));
        pr->drawPath(light);
    }

    // forehead M stripes + temple stripes
    pr->setBrush(kSlate);
    {
        QPainterPath s;
        s.moveTo(263, 116); s.cubicTo(266, 134, 267, 148, 270, 162);
        s.cubicTo(273, 148, 274, 134, 277, 116); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s;
        s.moveTo(233, 121); s.cubicTo(238, 137, 247, 150, 260, 160);
        s.cubicTo(254, 146, 250, 134, 248, 123); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s;
        s.moveTo(208, 131); s.cubicTo(209, 142, 214, 151, 222, 158);
        s.cubicTo(218, 146, 216, 138, 216, 129); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s;
        s.moveTo(307, 121); s.cubicTo(302, 137, 293, 150, 280, 160);
        s.cubicTo(286, 146, 290, 134, 292, 123); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s;
        s.moveTo(332, 131); s.cubicTo(331, 142, 326, 151, 318, 158);
        s.cubicTo(322, 146, 324, 138, 324, 129); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s;
        s.moveTo(157, 180); s.cubicTo(172, 178, 186, 182, 198, 190);
        s.cubicTo(184, 192, 170, 190, 155, 190); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s;
        s.moveTo(153, 201); s.cubicTo(166, 199, 180, 203, 192, 210);
        s.cubicTo(178, 211, 166, 212, 151, 214); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s;
        s.moveTo(383, 180); s.cubicTo(368, 178, 354, 182, 342, 190);
        s.cubicTo(356, 192, 370, 190, 385, 190); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s;
        s.moveTo(387, 201); s.cubicTo(374, 199, 360, 203, 348, 210);
        s.cubicTo(362, 211, 374, 212, 389, 214); s.closeSubpath();
        pr->drawPath(s);
    }

    // cream blaze / lower face
    pr->setPen(Qt::NoPen);
    pr->setBrush(kCream);
    pr->drawPath(blaze);

    pr->save();
    pr->setClipPath(blaze);
    {
        // cel shadow on the right cheek
        QPainterPath sh;
        sh.moveTo(390, 226);
        sh.cubicTo(386, 252, 370, 276, 342, 290);
        sh.cubicTo(322, 300, 300, 304, 284, 305);
        sh.cubicTo(318, 293, 344, 272, 356, 247);
        sh.cubicTo(368, 244, 380, 236, 390, 226);
        sh.closeSubpath();
        pr->setBrush(alpha(kTaupe2, 0.48));
        pr->drawPath(sh);
    }
    {
        QPainterPath sh;
        sh.moveTo(150, 226);
        sh.cubicTo(158, 252, 176, 274, 204, 288);
        sh.cubicTo(186, 292, 166, 282, 154, 264);
        sh.cubicTo(149, 250, 148, 238, 150, 226);
        sh.closeSubpath();
        pr->setBrush(alpha(kTaupe2, 0.36));
        pr->drawPath(sh);
    }
    // bright muzzle puffs
    pr->setBrush(alpha(kCreamHi, 0.86));
    pr->drawEllipse(QPointF(238.0, 248.0), 24.0, 16.0);
    pr->drawEllipse(QPointF(302.0, 248.0), 24.0, 16.0);
    // cheek hatch lines
    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(1.8, alpha(kInk, 0.22)));
    for (int i = 0; i < 4; ++i) {
        const QPointF a(354 + i * 3.2, 258 + i * 6.0);
        pr->drawLine(a, a + QPointF(13.0, 6.5));
    }
    pr->setPen(inkPen(1.8, alpha(kInk, 0.18)));
    for (int i = 0; i < 3; ++i) {
        const QPointF a(164 + i * 3.0, 252 + i * 7.0);
        pr->drawLine(a, a + QPointF(10.0, 7.5));
    }
    pr->restore();

    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(2.8, alpha(kInk, 0.92)));
    pr->drawPath(blaze);
    pr->restore();

    // skull outline
    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(5.4));
    pr->drawPath(skull);

    // cheek-tuft accents
    pr->setPen(inkPen(2.6, alpha(kInk, 0.62)));
    pr->drawLine(QPointF(146, 234), QPointF(160, 231));
    pr->drawLine(QPointF(150, 265), QPointF(167, 260));
    pr->drawLine(QPointF(394, 234), QPointF(380, 231));
    pr->drawLine(QPointF(390, 265), QPointF(373, 260));
    pr->restore();
}

void CatRig::drawEye(QPainter *pr, QPointF center, bool right, double open, double crescent)
{
    double blink = qMax(m_blinkCur, qBound(0.0, m_yawnEnv * 0.72 + m_stretchEnv * 0.35, 1.0));
    blink *= (1.0 - 0.85 * crescent);

    const double closedA = smooth01((blink - 0.52) / 0.30);
    const double openA = (1.0 - crescent) * (1.0 - closedA);
    const double crescentA = crescent * (1.0 - 0.15 * blink);

    pr->save();
    pr->translate(center);
    if (right)
        pr->scale(-1.0, 1.0);

    // ---------- open eye ----------
    if (openA > 0.015) {
        pr->save();
        pr->setOpacity(pr->opacity() * openA);
        const double sharp = p(P_EyeSharp);
        const double h = 44.0 * qBound(0.10, open * (1.0 - 0.88 * blink), 1.16);

        const QPointF outer(-24.0, -2.0 + sharp * 1.8);
        const QPointF inner(22.0, 2.0 + sharp * 8.0);
        const QPointF u1(-15.0, -2.0 - h * 0.95);
        const QPointF u2(8.0, 3.0 + sharp * 8.0 - h * 0.86);
        const QPointF l1(14.0, 5.0 + h * 0.62);
        const QPointF l2(-12.0, 2.0 + h * 0.56);

        QPainterPath upper;
        upper.moveTo(outer);
        upper.cubicTo(u1, u2, inner);
        QPainterPath eye;
        eye.moveTo(outer);
        eye.cubicTo(u1, u2, inner);
        eye.cubicTo(l1, l2, outer);
        eye.closeSubpath();

        pr->setPen(Qt::NoPen);
        pr->setBrush(kCreamHi2);
        pr->drawPath(eye);

        pr->save();
        pr->setClipPath(eye);
        // shadow cast by the upper lid
        pr->setBrush(Qt::NoBrush);
        pr->setPen(QPen(alpha(kTaupe, 0.42), 5.0, Qt::SolidLine, Qt::RoundCap));
        pr->drawPath(upper);

        // iris + pupil that tracks the cursor
        const double pupilSize = p(P_PupilSize);
        const double irisR = 11.2 * (0.78 + 0.24 * pupilSize);
        const double gx = (right ? -1.0 : 1.0) * m_gSX * m_gS * 6.4;
        const double gy = m_gSY * m_gS * 4.0;
        const QPointF ic(0.5 + gx, -0.5 + gy);

        double blend = qBound(0.0, 0.12 + 0.66 * qMax(p(P_FxAnger), sharp * 0.72), 0.88);
        blend *= (1.0 - 0.25 * p(P_FxSparkle));
        const QColor irisCol = mixColor(kOliveGold, m_accentCur, blend);
        pr->setPen(QPen(alpha(kInk2, 0.62), 1.9));
        pr->setBrush(irisCol);
        pr->drawEllipse(ic, irisR, irisR);
        // warm lower glint and darker upper iris band
        pr->save();
        QPainterPath irisClip;
        irisClip.addEllipse(ic, irisR - 1.0, irisR - 1.0);
        pr->setClipPath(irisClip);
        pr->setPen(Qt::NoPen);
        pr->setBrush(alpha(kCreamHi, 0.30));
        pr->drawEllipse(ic + QPointF(0.0, irisR * 0.62), irisR * 0.72, irisR * 0.40);
        pr->setBrush(alpha(kInk2, 0.30));
        pr->drawEllipse(ic + QPointF(0.0, -irisR * 0.78), irisR * 1.1, irisR * 0.62);
        pr->restore();

        const double slit = 1.0 - 0.60 * qMax(sharp * 0.85, p(P_FxAnger));
        const double prx = qMax(1.15, 3.6 * (0.62 + 0.50 * pupilSize) * slit);
        const double pry = 8.6 * (0.78 + 0.26 * pupilSize);
        pr->setPen(Qt::NoPen);
        pr->setBrush(kInk);
        pr->drawEllipse(ic, prx, pry);
        // highlights
        pr->setBrush(kCreamHi2);
        pr->drawEllipse(ic + QPointF(-irisR * 0.36, -irisR * 0.44), 2.5, 2.5);
        pr->setBrush(alpha(kCreamHi2, 0.8));
        pr->drawEllipse(ic + QPointF(irisR * 0.34, irisR * 0.40), 1.2, 1.2);
        pr->restore();

        // upper lid (bold ink) and lower lid (thin ink)
        pr->setBrush(Qt::NoBrush);
        pr->setPen(inkPen(4.5));
        pr->drawPath(upper);
        pr->setPen(inkPen(4.0));
        pr->drawLine(outer, outer + QPointF(-6.0, -3.8 - 2.0 * sharp)); // outer lash flick
        QPainterPath lower;
        lower.moveTo(inner);
        lower.cubicTo(l1, l2, outer);
        pr->setPen(inkPen(2.2, alpha(kInk2, 0.75)));
        pr->drawPath(lower);
        // eyelid fold crease
        QPainterPath crease;
        crease.moveTo(outer + QPointF(3.0, -9.0));
        crease.cubicTo(u1 + QPointF(0.0, -8.0), u2 + QPointF(0.0, -8.0), inner + QPointF(-2.0, -7.0));
        pr->setPen(inkPen(2.2, alpha(kSlate2, 0.62)));
        pr->drawPath(crease);
        pr->restore();
    }

    // ---------- closed/blinking lid ----------
    if (closedA > 0.015) {
        pr->save();
        pr->setOpacity(pr->opacity() * closedA);
        QPainterPath lid;
        lid.moveTo(-23.0, -1.0);
        lid.cubicTo(-12.0, 9.0, 10.0, 9.5, 22.0, 2.0);
        pr->setBrush(Qt::NoBrush);
        pr->setPen(inkPen(4.5));
        pr->drawPath(lid);
        pr->drawLine(QPointF(-23.0, 0.0), QPointF(-28.0, 4.0));
        pr->setPen(inkPen(2.0, alpha(kTaupe, 0.72)));
        QPainterPath fold;
        fold.moveTo(-11.0, 12.5);
        fold.cubicTo(-2.0, 15.0, 8.0, 15.0, 15.0, 12.0);
        pr->drawPath(fold);
        pr->restore();
    }

    // ---------- happy crescent ^ ----------
    if (crescentA > 0.015) {
        pr->save();
        pr->setOpacity(pr->opacity() * crescentA);
        QPainterPath arc;
        arc.moveTo(-23.0, 6.5);
        arc.cubicTo(-18.0, -10.0, 11.0, -12.5, 23.0, 3.0);
        pr->setBrush(Qt::NoBrush);
        pr->setPen(inkPen(5.0));
        pr->drawPath(arc);
        pr->drawLine(QPointF(-23.0, 6.0), QPointF(-28.5, 1.0));
        // tiny warm accent at the outer corner
        pr->setPen(inkPen(2.2, alpha(m_accentCur, 0.85)));
        pr->drawLine(QPointF(-27.0, 11.0), QPointF(-21.0, 12.0));
        pr->restore();
    }

    pr->restore();
}

void CatRig::drawFace(QPainter *pr)
{
    const double browH = p(P_BrowHeight);
    const double browA = p(P_BrowAngle);
    const double sharp = p(P_EyeSharp);

    // eyebrows
    for (int side = 0; side < 2; ++side) {
        pr->save();
        pr->translate(side == 0 ? 220.0 : 320.0, 211.0);
        if (side == 1)
            pr->scale(-1.0, 1.0);
        const double baseY = -38.0 - browH * 9.0 + (browA < 0.0 ? -browA * 3.0 : 0.0);
        const QPointF outer(-23.0, baseY - browA * 4.0);
        const QPointF inner(19.0, baseY + browA * 12.0);
        const QPointF ctrl(-2.0, baseY - 10.0 - browH * 2.0 + browA * 4.0);
        QPainterPath brow;
        brow.moveTo(outer);
        brow.quadTo(ctrl, inner);
        pr->setBrush(Qt::NoBrush);
        pr->setPen(inkPen(7.8 + 0.6 * qMax(0.0, browA) + 0.4 * browH));
        pr->drawPath(brow);
        // little inner brow tuft for a sharper ink-brush look
        pr->setPen(inkPen(3.4, alpha(kInk, 0.9)));
        pr->drawLine(inner + QPointF(-5.0, 2.0), inner + QPointF(3.0, 4.0 + browA * 2.0));
        pr->restore();
    }

    // furrow creases between the brows when angry
    const double furrow = qBound(0.0, (browA - 0.2) / 0.65, 1.0);
    if (furrow > 0.02) {
        pr->save();
        pr->setPen(inkPen(2.6, alpha(kInk, 0.8 * furrow)));
        pr->drawLine(QPointF(263.5, 178.0), QPointF(267.0, 186.5));
        pr->drawLine(QPointF(276.5, 178.0), QPointF(273.0, 186.5));
        pr->drawLine(QPointF(270.0, 173.5), QPointF(270.0, 181.0));
        pr->restore();
    }

    // eyes
    const double smile = p(P_EyeSmile);
    const double eyeOpen = qMax(0.0, p(P_EyeOpen));
    const double squint = p(P_EyeSquint);
    const double smileClose = smile * qBound(0.0, 1.25 - eyeOpen, 1.0);
    const double crescent = smooth01((smileClose - 0.38) / 0.30);
    const double openBase = eyeOpen * (1.0 - 0.52 * squint);

    drawEye(pr, QPointF(220.0, 211.0), false, openBase, crescent);
    drawEye(pr, QPointF(320.0, 211.0), true, openBase, crescent);

    // nose
    {
        QPainterPath nose;
        nose.moveTo(260, 231);
        nose.quadTo(270, 226.5, 280, 231);
        nose.quadTo(279, 239, 270, 244.5);
        nose.quadTo(261, 239, 260, 231);
        nose.closeSubpath();
        pr->setPen(inkPen(2.5));
        pr->setBrush(mixColor(kSlate, m_accentCur, 0.16 * qMax(p(P_FxAnger), sharp * 0.5)));
        pr->drawPath(nose);
        pr->setPen(Qt::NoPen);
        pr->setBrush(alpha(kCreamHi, 0.82));
        pr->drawEllipse(QPointF(265.2, 232.0), 2.4, 1.5);
        pr->setBrush(alpha(kInk, 0.72));
        pr->drawEllipse(QPointF(264.2, 237.2), 1.1, 1.4);
        pr->drawEllipse(QPointF(275.8, 237.2), 1.1, 1.4);
    }

    // mouth
    const double talk = qBound(0.0, m_mouthOpenProp, 1.2);
    const double open = qBound(0.0, qMax(talk * 0.80, qMax(m_yawnEnv * 0.95, m_roarEnv * 0.86)), 1.08);
    const double mouthSmile = smooth01(qBound(0.0, smile * 0.92 + p(P_FxSparkle) * 0.35 + (1.0 - sharp) * 0.10, 1.0));
    const double snarl = qBound(0.0, p(P_FxAnger) * 0.8 + qMax(0.0, browA) * 0.32 + sharp * 0.22, 1.0);
    drawMouth(pr, open, m_yawnEnv, mouthSmile, snarl);

    drawWhiskers(pr);
}

void CatRig::drawMouth(QPainter *pr, double open, double yawn, double smile, double snarl)
{
    // philtrum
    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(3.2));
    pr->drawLine(QPointF(270.0, 244.0), QPointF(270.0, 250.0));

    const double closedA = 1.0 - smooth01((open - 0.035) / 0.14);
    const double openA = smooth01((open - 0.035) / 0.14);

    // relaxed / talking-closed mouth
    if (closedA > 0.015) {
        pr->save();
        pr->setOpacity(pr->opacity() * closedA);
        const double cornerY = 253.0 - smile * 7.0 + snarl * 4.6;
        const double ctrlY = 259.0 + smile * 1.4 - snarl * 0.8;
        QPainterPath left;
        left.moveTo(270.0, 250.0);
        left.cubicTo(265.0, ctrlY, 250.0, ctrlY - 0.5, 239.0, cornerY);
        QPainterPath right;
        right.moveTo(270.0, 250.0);
        right.cubicTo(275.0, ctrlY, 290.0, ctrlY - 0.5, 301.0, cornerY);
        pr->setPen(inkPen(3.5));
        pr->drawPath(left);
        pr->drawPath(right);
        // small corner ticks
        pr->setPen(inkPen(2.6, alpha(kInk, 0.8)));
        const double tick = smile > snarl ? -2.6 * smile : 2.0 + 1.4 * snarl;
        pr->drawLine(QPointF(239.0, cornerY), QPointF(234.5, cornerY + tick));
        pr->drawLine(QPointF(301.0, cornerY), QPointF(305.5, cornerY + tick));
        // lower-lip hint
        pr->setPen(inkPen(2.0, alpha(kTaupe, 0.75)));
        pr->drawLine(QPointF(263.0, 266.5 + smile * 0.8), QPointF(277.0, 266.5 + smile * 0.8));
        pr->restore();
    }

    // open mouth (talking / yawn / roar)
    if (openA > 0.015) {
        pr->save();
        pr->setOpacity(pr->opacity() * openA);
        const double W = qMax(9.0, 15.0 + 6.5 * smile + 5.0 * snarl + 2.5 * open - 2.5 * yawn);
        const double H = 3.5 + 15.0 * open + 5.0 * smile * open + 8.0 * yawn + 3.0 * snarl;
        const double cornerY = 251.0 - smile * 2.0 + snarl * 3.2;
        const double topCtrlY = 245.5 - smile * 2.0 - snarl * 1.5;

        QPainterPath mouth;
        mouth.moveTo(270.0 - W, cornerY);
        mouth.cubicTo(270.0 - W * 0.52, topCtrlY, 270.0 + W * 0.52, topCtrlY, 270.0 + W, cornerY);
        mouth.cubicTo(270.0 + W * 0.84, cornerY + 1.0 + H, 270.0 - W * 0.84, cornerY + 1.0 + H, 270.0 - W, cornerY);
        mouth.closeSubpath();

        pr->setPen(Qt::NoPen);
        pr->setBrush(kInk2);
        pr->drawPath(mouth);

        pr->save();
        pr->setClipPath(mouth);
        // tongue
        pr->setBrush(mixColor(kRust, m_accentCur, 0.22));
        pr->drawEllipse(QPointF(270.0, cornerY + H * 1.02), W * 0.66, qMax(3.0, H * 0.52));
        // upper inner shadow
        pr->setBrush(alpha(kInk, 0.55));
        pr->drawEllipse(QPointF(270.0, cornerY - H * 0.42), W * 0.95, H * 0.48);
        // fangs
        const double fangLen = 3.2 + 2.2 * (1.0 - smile) + 2.6 * snarl + 1.6 * open;
        for (int side = -1; side <= 1; side += 2) {
            QPainterPath fang;
            const double fx = 270.0 + side * W * 0.52;
            fang.moveTo(fx - 4.0, cornerY - 1.0);
            fang.lineTo(fx + 4.0, cornerY - 1.0);
            fang.lineTo(fx + side * 0.6, cornerY + fangLen + 2.0);
            fang.closeSubpath();
            pr->setPen(inkPen(1.9));
            pr->setBrush(kCreamHi2);
            pr->drawPath(fang);
        }
        pr->restore();

        pr->setBrush(Qt::NoBrush);
        pr->setPen(inkPen(3.8));
        pr->drawPath(mouth);

        // soft smile corner ticks
        pr->setPen(inkPen(2.8, alpha(kInk, 0.9)));
        if (smile > 0.35) {
            pr->drawLine(QPointF(270.0 - W, cornerY), QPointF(270.0 - W - 4.5, cornerY - 2.5));
            pr->drawLine(QPointF(270.0 + W, cornerY), QPointF(270.0 + W + 4.5, cornerY - 2.5));
        }
        pr->restore();
    }

    // nose-bridge snarl wrinkles
    if (snarl > 0.3) {
        pr->save();
        pr->setPen(inkPen(2.2, alpha(kInk, 0.7 * smooth01((snarl - 0.3) / 0.5))));
        pr->drawLine(QPointF(258.0, 222.0), QPointF(252.5, 217.5));
        pr->drawLine(QPointF(282.0, 222.0), QPointF(287.5, 217.5));
        pr->drawLine(QPointF(256.0, 227.5), QPointF(251.0, 226.0));
        pr->drawLine(QPointF(284.0, 227.5), QPointF(289.0, 226.0));
        pr->restore();
    }
}

void CatRig::drawWhiskers(QPainter *pr)
{
    const double tension = qBound(0.0, p(P_WhiskerTension), 1.0);
    const double swing = std::sin(m_time * 1.45) * (0.8 + 0.8 * tension) +
                         std::sin(m_time * 2.75 + 1.0) * 0.45;

    pr->save();
    pr->setBrush(Qt::NoBrush);
    for (int side = -1; side <= 1; side += 2) {
        const double s = side;
        struct Whisker { double bx, by, ex, ey, bow; };
        const Whisker defs[3] = {
            {34.0, 242.0, 82.0, -8.0, -6.5},
            {38.0, 249.0, 102.0, 2.0, -7.0},
            {35.0, 256.0, 95.0, 17.0, -5.0}};
        for (int k = 0; k < 3; ++k) {
            const QPointF base(270.0 + s * defs[k].bx, defs[k].by);
            QPointF d(s * defs[k].ex * (1.0 - 0.10 * tension), defs[k].ey);
            const double ang = s * swing * (0.75 + k * 0.22) - s * tension * 2.6;
            d = rotateDeg(d, ang);
            const QPointF tip = base + d + QPointF(0.0, std::sin(m_time * 1.9 + k * 0.9 + (side > 0 ? 1.2 : 0.0)) * 1.3);
            const QPointF c1 = base + d * 0.34 + QPointF(0.0, defs[k].bow - 2.0 * tension);
            const QPointF c2 = base + d * 0.72 + QPointF(0.0, defs[k].bow * 0.35 + 1.5 + k * 0.8);
            QPainterPath w;
            w.moveTo(base);
            w.cubicTo(c1, c2, tip);
            pr->setPen(inkPen(2.5, alpha(kInk, 0.90)));
            pr->drawPath(w);
            // tiny follicle dots on the whisker pad
            pr->setPen(Qt::NoPen);
            pr->setBrush(alpha(kInk, 0.72));
            pr->drawEllipse(base + QPointF(-s * 2.0, -1.0 + k * 2.4), 1.5, 1.5);
        }
    }
    pr->restore();
}

} // namespace catpet
