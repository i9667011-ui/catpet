#include "CatRig.h"

#include <QPainter>
#include <cmath>

namespace catpet {

namespace {

const QColor kInk("#1c1b19");
const QColor kInk2("#313130");
const QColor kSlate("#42413E");
const QColor kTaupe("#837C6C");
const QColor kTaupe2("#938A77");
const QColor kSand("#B4A68C");
const QColor kSand2("#CABA9C");
const QColor kCream("#EAD6B3");
const QColor kCreamHi("#f0e4c5");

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

QPainterPath torsoPath()
{
    QPainterPath p;
    p.moveTo(222, 284);
    p.cubicTo(200, 290, 186, 314, 176, 342);
    p.cubicTo(158, 368, 144, 402, 142, 438);
    p.cubicTo(140, 466, 150, 490, 172, 499);
    p.cubicTo(196, 507, 234, 504, 270, 504);
    p.cubicTo(306, 504, 344, 507, 368, 499);
    p.cubicTo(390, 490, 400, 466, 398, 438);
    p.cubicTo(396, 402, 382, 368, 364, 342);
    p.cubicTo(354, 314, 340, 290, 318, 284);
    p.closeSubpath();
    return p;
}

} // namespace

void CatRig::paint(QPainter *pr)
{
    if (!pr)
        return;
    pr->setRenderHint(QPainter::Antialiasing, true);
    pr->setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (m_facing < 0) {
        pr->save();
        pr->translate(kCx, 0.0);
        pr->scale(-1.0, 1.0);
        pr->translate(-kCx, 0.0);
    }

    // back-to-front layering: tail -> torso/legs -> head -> FX
    drawTailBack(pr);

    pr->save();
    pr->translate(kCx + m_bodyX, kGround + m_bodyY);
    pr->rotate(m_bodyRot);
    pr->scale(m_bodySx, m_bodySy);
    pr->translate(-kCx, -kGround);
    drawTorso(pr);
    drawLegsAndPaws(pr);
    pr->restore();

    drawHead(pr);
    drawEffects(pr);

    if (m_facing < 0)
        pr->restore();
}

void CatRig::drawTorso(QPainter *pr)
{
    const QPainterPath body = torsoPath();
    pr->save();
    pr->setPen(Qt::NoPen);
    pr->setBrush(kSand);
    pr->drawPath(body);

    pr->setClipPath(body);
    drawTorsoDetails(pr, body);
    drawChest(pr, body);

    // hard cast shadow under the head, falling across the bib and shoulders
    QPainterPath cast;
    cast.moveTo(212, 274);
    cast.cubicTo(212, 300, 236, 320, 270, 326);
    cast.cubicTo(304, 320, 328, 300, 328, 274);
    cast.closeSubpath();
    pr->setPen(Qt::NoPen);
    pr->setBrush(alpha(kTaupe, 0.84));
    pr->drawPath(cast);
    pr->setPen(inkPen(1.9, alpha(kInk, 0.30)));
    const double hx[] = {234, 250, 266, 282, 298, 312};
    for (int i = 0; i < 6; ++i) {
        const double x = hx[i];
        const double top = 304 + std::abs(x - 270.0) * 0.16;
        pr->drawLine(QPointF(x, top), QPointF(x + 7.0, top + 10.5));
    }
    pr->setClipping(false);

    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(5.2));
    pr->drawPath(body);
    pr->restore();
}

void CatRig::drawTorsoDetails(QPainter *pr, const QPainterPath &)
{
    // warm highlight along the lit (left) flank
    QPainterPath highlight;
    highlight.moveTo(171, 342);
    highlight.cubicTo(154, 372, 143, 408, 142, 442);
    highlight.cubicTo(143, 462, 150, 480, 166, 493);
    highlight.cubicTo(158, 468, 158, 438, 166, 410);
    highlight.cubicTo(173, 384, 186, 357, 201, 331);
    highlight.closeSubpath();
    pr->setPen(Qt::NoPen);
    pr->setBrush(kSand2);
    pr->drawPath(highlight);

    QPainterPath shoulderLight;
    shoulderLight.moveTo(198, 302);
    shoulderLight.cubicTo(224, 288, 256, 285, 286, 288);
    shoulderLight.cubicTo(262, 297, 236, 310, 214, 334);
    shoulderLight.cubicTo(208, 322, 202, 312, 198, 302);
    shoulderLight.closeSubpath();
    pr->setBrush(alpha(kSand2, 0.85));
    pr->drawPath(shoulderLight);

    // cel shadow on the right flank
    QPainterPath shadow;
    shadow.moveTo(364, 332);
    shadow.cubicTo(380, 364, 397, 402, 399, 444);
    shadow.cubicTo(400, 472, 388, 493, 366, 501);
    shadow.cubicTo(379, 478, 381, 446, 373, 412);
    shadow.cubicTo(367, 384, 355, 356, 343, 332);
    shadow.closeSubpath();
    pr->setBrush(kTaupe2);
    pr->drawPath(shadow);

    QPainterPath deepShadow;
    deepShadow.moveTo(383, 367);
    deepShadow.cubicTo(396, 404, 399, 444, 394, 472);
    deepShadow.cubicTo(392, 486, 384, 497, 372, 502);
    deepShadow.cubicTo(384, 480, 388, 446, 383, 410);
    deepShadow.closeSubpath();
    pr->setBrush(alpha(kTaupe, 0.78));
    pr->drawPath(deepShadow);

    // tabby flank stripes
    const QPainterPath stripes[] = {
        QPainterPath(QPointF(148, 350)), QPainterPath(QPointF(140, 390)),
        QPainterPath(QPointF(138, 442))};
    Q_UNUSED(stripes);
    auto stripe = [pr](QPointF a, QPointF b, QPointF c, QPointF d, bool mirror) {
        QPainterPath s;
        if (!mirror) {
            s.moveTo(a); s.cubicTo(b, c, d); s.closeSubpath();
        } else {
            QTransform t; t.translate(540.0, 0.0); t.scale(-1.0, 1.0);
            QPainterPath raw;
            raw.moveTo(a); raw.cubicTo(b, c, d); raw.closeSubpath();
            s = t.map(raw);
        }
        return s;
    };
    pr->setPen(Qt::NoPen);
    pr->setBrush(kSlate);
    // left side stripes
    pr->drawPath(stripe(QPointF(150, 350), QPointF(174, 348), QPointF(196, 358), QPointF(211, 371), false));
    {
        QPainterPath s; s.moveTo(211, 371); s.cubicTo(193, 369, 173, 368, 144, 370); s.closeSubpath();
        pr->drawPath(s);
    }
    {
        QPainterPath s; s.moveTo(140, 390); s.cubicTo(166, 386, 190, 392, 207, 403);
        s.cubicTo(188, 403, 166, 404, 138, 410); s.closeSubpath(); pr->drawPath(s);
    }
    {
        QPainterPath s; s.moveTo(138, 442); s.cubicTo(158, 436, 178, 438, 195, 447);
        s.cubicTo(177, 450, 158, 452, 137, 459); s.closeSubpath(); pr->drawPath(s);
    }
    // right side stripes
    {
        QPainterPath s; s.moveTo(390, 350); s.cubicTo(366, 348, 344, 358, 329, 371);
        s.cubicTo(347, 369, 367, 368, 396, 370); s.closeSubpath(); pr->drawPath(s);
    }
    {
        QPainterPath s; s.moveTo(400, 390); s.cubicTo(374, 386, 350, 392, 333, 403);
        s.cubicTo(352, 403, 374, 404, 402, 410); s.closeSubpath(); pr->drawPath(s);
    }
    {
        QPainterPath s; s.moveTo(402, 442); s.cubicTo(382, 436, 362, 438, 345, 447);
        s.cubicTo(363, 450, 382, 452, 403, 459); s.closeSubpath(); pr->drawPath(s);
    }

    // inner haunch crease lines
    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(2.5, alpha(kInk2, 0.42)));
    QPainterPath creaseL; creaseL.moveTo(186, 372); creaseL.cubicTo(171, 402, 165, 442, 175, 478);
    pr->drawPath(creaseL);
    QPainterPath creaseR; creaseR.moveTo(354, 372); creaseR.cubicTo(369, 402, 375, 442, 365, 478);
    pr->drawPath(creaseR);

    // warm hatch-line shading on both flanks
    pr->setPen(inkPen(1.8, alpha(kInk, 0.31)));
    for (int i = 0; i < 7; ++i) {
        const QPointF a(358 + i * 2.8, 420 + i * 7.2);
        pr->drawLine(a, a + QPointF(14.0, 6.5));
    }
    pr->setPen(inkPen(1.8, alpha(kInk, 0.24)));
    for (int i = 0; i < 5; ++i) {
        const QPointF a(159 + i * 2.4, 436 + i * 7.6);
        pr->drawLine(a, a + QPointF(11.0, 5.6));
    }
    // little fur ticks near the shadow boundary
    pr->setPen(inkPen(2.2, alpha(kInk2, 0.48)));
    pr->drawLine(QPointF(176, 334), QPointF(186, 340));
    pr->drawLine(QPointF(356, 343), QPointF(365, 337));
}

void CatRig::drawChest(QPainter *pr, const QPainterPath &)
{
    QPainterPath bib;
    bib.moveTo(236, 293);
    bib.cubicTo(224, 308, 215, 326, 214, 344);
    bib.cubicTo(201, 348, 198, 356, 211, 360);
    bib.cubicTo(206, 371, 208, 380, 218, 385);
    bib.lineTo(206, 395);
    bib.cubicTo(220, 401, 230, 404, 238, 405);
    bib.lineTo(232, 419);
    bib.cubicTo(246, 435, 294, 435, 308, 419);
    bib.lineTo(302, 405);
    bib.cubicTo(312, 404, 322, 401, 334, 395);
    bib.lineTo(322, 385);
    bib.cubicTo(332, 380, 333, 371, 328, 360);
    bib.cubicTo(341, 356, 338, 348, 325, 344);
    bib.cubicTo(325, 326, 314, 308, 304, 293);
    bib.cubicTo(290, 287, 250, 287, 236, 293);
    bib.closeSubpath();

    pr->setPen(Qt::NoPen);
    pr->setBrush(kCream);
    pr->drawPath(bib);

    pr->save();
    pr->setClipPath(bib);
    // bright upper-left puff
    QPainterPath lit;
    lit.moveTo(244, 302);
    lit.cubicTo(232, 322, 228, 342, 235, 355);
    lit.cubicTo(250, 363, 266, 366, 282, 362);
    lit.cubicTo(274, 342, 274, 318, 284, 298);
    lit.closeSubpath();
    pr->setPen(Qt::NoPen);
    pr->setBrush(kCreamHi);
    pr->drawPath(lit);
    // warm shadow on the right of the bib
    QPainterPath bibShade;
    bibShade.moveTo(306, 342);
    bibShade.cubicTo(320, 364, 318, 396, 294, 424);
    bibShade.cubicTo(314, 416, 330, 400, 334, 378);
    bibShade.cubicTo(334, 364, 320, 348, 306, 342);
    bibShade.closeSubpath();
    pr->setBrush(alpha(kTaupe2, 0.42));
    pr->drawPath(bibShade);
    pr->restore();

    // chest fur strokes + outline
    pr->setBrush(Qt::NoBrush);
    pr->setPen(inkPen(2.4, alpha(kInk, 0.58)));
    {
        QPainterPath fur; fur.moveTo(270, 348); fur.cubicTo(267, 358, 268, 368, 271, 377);
        pr->drawPath(fur);
        pr->drawLine(QPointF(270, 388), QPointF(263, 377));
        pr->drawLine(QPointF(270, 388), QPointF(277, 377));
        pr->setPen(inkPen(2.2, alpha(kInk, 0.42)));
        pr->drawLine(QPointF(248, 395), QPointF(243, 386));
        pr->drawLine(QPointF(292, 398), QPointF(297, 389));
    }
    pr->setPen(inkPen(4.4));
    pr->drawPath(bib);
}

void CatRig::drawLegsAndPaws(QPainter *pr)
{
    const double stand = (m_runSpeed > 0.01) ? 0.0 : p(P_Stand);
    const double loaf = p(P_Loaf) * (1.0 - stand);
    const double pawTap = p(P_PawTap);
    const double purr = p(P_Purr);
    const double stretch = m_stretchEnv;
    const double run = m_runSpeed;
    const double strideL = (run > 0.01) ? std::sin(m_runPhase) * 26.0 * run : 0.0;
    const double strideR = -strideL;

    // back paws peeking out at the haunches (or planted as two hind legs when standing on 2 legs)
    auto drawBackPaw = [&](bool right) {
        const double stride = right ? strideL : strideR;
        pr->save();
        if (right) {
            pr->translate(540.0, 0.0);
            pr->scale(-1.0, 1.0);
        }
        pr->translate(stand * 46.0 + stride * 0.45, -loaf * 2.0 + stand * 52.0 - qMax(0.0, stride) * 0.35);
        if (stand > 0.01) {
            // draw clear hind legs supporting the standing cat
            QPainterPath hindLeg;
            hindLeg.moveTo(156, 424);
            hindLeg.cubicTo(154, 456, 156, 476, 160, 492);
            hindLeg.lineTo(198, 492);
            hindLeg.cubicTo(197, 472, 195, 450, 193, 424);
            hindLeg.closeSubpath();
            pr->setPen(Qt::NoPen);
            pr->setBrush(kSand);
            pr->drawPath(hindLeg);
            pr->setBrush(Qt::NoBrush);
            pr->setPen(inkPen(4.6));
            pr->drawLine(QPointF(156, 428), QPointF(160, 490));
            pr->drawLine(QPointF(193, 430), QPointF(198, 490));
        }
        QPainterPath bp;
        bp.moveTo(158, 492);
        bp.cubicTo(157, 481, 170, 476, 185, 477);
        bp.cubicTo(199, 478, 208, 486, 208, 495);
        bp.cubicTo(208, 503, 198, 505, 184, 505);
        bp.cubicTo(170, 505, 158, 500, 158, 492);
        bp.closeSubpath();
        pr->setPen(Qt::NoPen);
        pr->setBrush(kCream);
        pr->drawPath(bp);
        pr->setBrush(Qt::NoBrush);
        pr->setPen(inkPen(4.6));
        pr->drawPath(bp);
        pr->setPen(inkPen(2.8));
        pr->drawLine(QPointF(174, 484), QPointF(174, 501));
        pr->drawLine(QPointF(188, 485), QPointF(188, 502));
        pr->setPen(inkPen(2.0, alpha(kInk, 0.40)));
        pr->drawLine(QPointF(166, 499), QPointF(197, 500));
        pr->restore();
    };
    drawBackPaw(false);
    drawBackPaw(true);

    // paw lift for tapping / kneading / running
    const double knead = purr * 2.2;
    const double liftL = qMax(0.0, std::sin(m_pawPhase)) * 11.0 * pawTap +
                         qMax(0.0, std::sin(m_pawPhase * 0.5 + 0.4)) * knead +
                         qMax(0.0, strideL) * 0.7 -
                         stretch * 3.0;
    const double liftR = qMax(0.0, std::sin(m_pawPhase + M_PI)) * 11.0 * pawTap +
                         qMax(0.0, std::sin(m_pawPhase * 0.5 + M_PI * 0.5 + 0.4)) * knead +
                         qMax(0.0, strideR) * 0.7 -
                         stretch * 3.0;

    auto drawLeg = [&](bool right) {
        const double stride = right ? strideR : strideL;
        pr->save();
        if (right) {
            pr->translate(540.0, 0.0);
            pr->scale(-1.0, 1.0);
        }
        // tuck the legs slightly upward in loaf mode, raise high when standing on 2 legs, or swing when running
        if (stand > 0.001) {
            pr->translate(232.0, 360.0);
            pr->rotate(stand * 58.0);
            pr->scale(1.0 - 0.10 * stand, 1.0 - 0.42 * stand);
            pr->translate(-232.0, -360.0);
            pr->translate(-stand * 18.0, -stand * 16.0);
        } else if (run > 0.01) {
            pr->translate(235.0, 366.0);
            pr->rotate(stride * 0.9);
            pr->translate(-235.0, -366.0);
        }
        pr->translate(0.0, 365.0);
        pr->scale(1.0 - 0.02 * loaf, 1.0 - 0.18 * loaf);
        pr->translate(0.0, -365.0);

        // Straight, slightly tapered inked foreleg connecting from the chest ruff down into the paw
        QPainterPath legFill;
        legFill.moveTo(217, 366);
        legFill.cubicTo(212, 402, 212, 438, 215, 476);
        legFill.lineTo(254, 476);
        legFill.cubicTo(253, 440, 255, 402, 258, 368);
        legFill.cubicTo(246, 362, 229, 362, 217, 366);
        legFill.closeSubpath();
        pr->setPen(Qt::NoPen);
        pr->setBrush(kSand2);
        pr->drawPath(legFill);

        pr->save();
        pr->setClipPath(legFill);
        // subtle outer highlight and inner cel shadow so each leg reads as a rounded cylinder
        pr->setPen(Qt::NoPen);
        pr->setBrush(alpha(kTaupe2, 0.44));
        QPainterPath shade;
        shade.moveTo(242, 364);
        shade.cubicTo(239, 402, 239, 440, 241, 478);
        shade.lineTo(260, 478);
        shade.lineTo(262, 364);
        shade.closeSubpath();
        pr->drawPath(shade);

        // tabby cuff stripes across the foreleg
        pr->setBrush(alpha(kSlate, 0.85));
        QPainterPath st1;
        st1.moveTo(210, 404); st1.cubicTo(220, 401, 231, 401, 238, 404);
        st1.cubicTo(231, 410, 220, 412, 210, 411); st1.closeSubpath();
        pr->drawPath(st1);
        QPainterPath st2;
        st2.moveTo(211, 434); st2.cubicTo(221, 431, 230, 432, 236, 435);
        st2.cubicTo(230, 440, 221, 441, 211, 440); st2.closeSubpath();
        pr->drawPath(st2);
        pr->restore();

        // open-top side contours only (no floating rounded cap on the chest!)
        pr->setBrush(Qt::NoBrush);
        pr->setPen(inkPen(4.6));
        QPainterPath outerEdge;
        outerEdge.moveTo(217, 368);
        outerEdge.cubicTo(212, 402, 212, 438, 215, 475);
        pr->drawPath(outerEdge);
        QPainterPath innerEdge;
        innerEdge.moveTo(257, 376);
        innerEdge.cubicTo(254, 408, 253, 442, 254, 475);
        pr->drawPath(innerEdge);

        // subtle fur tuft hint at the top outer shoulder blend
        pr->setPen(inkPen(2.6, alpha(kInk, 0.65)));
        pr->drawLine(QPointF(214, 373), QPointF(222, 367));
        pr->setPen(inkPen(2.0, alpha(kInk, 0.28)));
        QPainterPath midCrease;
        midCrease.moveTo(227, 392);
        midCrease.cubicTo(225, 418, 225, 442, 226, 462);
        pr->drawPath(midCrease);
        pr->restore();
    };

    auto drawFrontPaw = [&](bool right, double lift) {
        const double stride = right ? strideR : strideL;
        pr->save();
        if (right) {
            pr->translate(540.0, 0.0);
            pr->scale(-1.0, 1.0);
        }
        if (stand > 0.001) {
            pr->translate(232.0, 360.0);
            pr->rotate(stand * 58.0);
            pr->translate(-232.0, -360.0);
            pr->translate(-stand * 18.0, -stand * 64.0);
        } else if (run > 0.01) {
            pr->translate(235.0, 366.0);
            pr->rotate(stride * 0.9);
            pr->translate(-235.0, -366.0);
        }
        pr->translate(-lift * 0.12, -lift - loaf * 2.0);
        pr->translate(240.0, 472.0);
        pr->rotate(-lift * 0.8);
        pr->translate(-240.0, -472.0);

        QPainterPath paw;
        paw.moveTo(213, 469);
        paw.cubicTo(207, 478, 210, 494, 224, 500);
        paw.cubicTo(239, 504, 256, 501, 262, 493);
        paw.cubicTo(268, 485, 263, 473, 252, 468);
        paw.cubicTo(240, 464, 223, 465, 213, 469);
        paw.closeSubpath();
        pr->setPen(Qt::NoPen);
        pr->setBrush(kCream);
        pr->drawPath(paw);
        pr->save();
        pr->setClipPath(paw);
        pr->setPen(Qt::NoPen);
        pr->setBrush(kCreamHi);
        pr->drawEllipse(QPointF(226.0, 476.0), 9.0, 5.5);
        pr->setBrush(alpha(kTaupe2, 0.36));
        pr->drawEllipse(QPointF(258.0, 497.0), 17.0, 10.0);
        pr->restore();
        pr->setBrush(Qt::NoBrush);
        pr->setPen(inkPen(4.8));
        pr->drawPath(paw);
        pr->setPen(inkPen(3.0));
        {
            QPainterPath toe1; toe1.moveTo(231, 479); toe1.cubicTo(230, 486, 230, 493, 231, 499);
            QPainterPath toe2; toe2.moveTo(246, 478); toe2.cubicTo(247, 485, 247, 493, 246, 499);
            pr->drawPath(toe1);
            pr->drawPath(toe2);
        }
        // little claws when tapping hard in angry mode
        if (p(P_FxAnger) > 0.45 && lift > 1.2) {
            pr->setPen(inkPen(2.6));
            for (double cx : {223.0, 237.0, 252.0}) {
                pr->drawLine(QPointF(cx, 498.0), QPointF(cx - 1.0, 505.0));
            }
        }
        pr->restore();
    };

    drawLeg(false);
    drawFrontPaw(false, liftL);
    drawLeg(true);
    drawFrontPaw(true, liftR);
}

} // namespace catpet
