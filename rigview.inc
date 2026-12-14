QList<float> depths;
QList<M> boneWorld;
M axisBasis;
V grip, pivotPoint;
Rig savedRig;
int axisHit = -1;
bool rigVisible(V x) const {
    if (e.through)
        return true;
    V q = cam.map(x);
    int u = int(q.x() * n / area.width()), v = int(q.y() * n / area.height());
    return u < 0 || v < 0 || u >= n || v >= n || depths.value(v * n + u, -1e30f) <= q.z() + .015;
}
V bonePoint(int j) const {
    auto &b = s.rig.bones.at(j / 2);
    return boneWorld.value(j / 2, s.rig.root).map(j % 2 ? b.b : b.a);
}
int nearJoint(QPointF p) const {
    int best = -1;
    double dist = 10;
    for (int j = 0; j < 2 * s.rig.bones.size(); j++) {
        if (!s.rig.bones.at(j / 2).visible)
            continue;
        V x = bonePoint(j);
        if (!rigVisible(x))
            continue;
        double d = QLineF(screen(x), p).length();
        if (j / 2 == e.bone)
            d -= .6;
        if (d < dist) {
            dist = d;
            best = j;
        }
    }
    return best;
}
int nearSegment(QPointF p) const {
    int best = -1;
    float dist = 8;
    for (int i = 0; i < s.rig.bones.size(); i++) {
        if (!s.rig.bones.at(i).visible)
            continue;
        V a = bonePoint(i * 2), b = bonePoint(i * 2 + 1);
        if (!rigVisible((a + b) / 2))
            continue;
        float d = Rig::distance(V(p), V(screen(a)), V(screen(b)));
        if (d < dist) {
            dist = d;
            best = i;
        }
    }
    return best;
}
void drawRig(QPainter &p) {
    auto &r = s.rig;
    faces.clear();
    Scene view = s;
    if (e.rigMode != 2) {
        view.clip = "";
        view.rig.bones.clear();
        view.rig.skins.clear();
        view.rig.links.clear();
    }
    n = view.res = qBound(160, area.width(), 650);
    auto img = view.render(e.frame, s.angle, &ids, true, nullptr, nullptr, &depths);
    p.setRenderHint(QPainter::Antialiasing);
    if (e.rigMode == 1 && e.hasBone()) {
        QList<int> marked;
        for (int i = 0; i < s.parts.size(); i++) {
            auto uid = s.parts.at(i).uid.toString();
            marked << (e.pendingLinks.contains(i)                    ? 2
                       : r.links.value(uid) == r.bones.at(e.bone).id ? 1
                                                                     : 0);
        }
        auto data = reinterpret_cast<QRgb *>(img.bits());
        for (int i = 0; i < ids.size(); i++) {
            int id = ids.at(i);
            if (id < 0 || !marked.at(id))
                continue;
            QRgb c = data[i];
            data[i] = marked.at(id) == 2 ? qRgb(255, 155 + qGreen(c) / 3, 60)
                                         : qRgb(60, 145 + qGreen(c) / 3, 155 + qBlue(c) / 3);
        }
    }
    p.setOpacity(e.modelOpacity / 100.);
    p.drawImage(area, img);
    p.setOpacity(1);
    for (auto &h : handles)
        h = QPainterPath();
    if (e.guide >= 0) {
        p.setPen(Qt::white);
        p.setBrush(QColor("#ffbd60"));
        for (auto k : e.landmarks.keys()) {
            auto a = screen(r.root.map(e.landmarks.value(k)));
            p.drawEllipse(a, 5, 5);
            p.drawText(a + QPointF(8, 0), QString::number(k + 1));
        }
        p.drawText(12, 22, e.steps.value(e.guide));
        return;
    }
    boneWorld = e.rigMode == 2 ? r.deltas(s.clip, e.frame) : QList<M>(r.bones.size());
    for (auto &m : boneWorld)
        m = r.root * m;
    if (e.weightPaint && e.hasBone() && e.skinPart >= 0 && e.skinPart < s.parts.size()) {
        auto points = s.bindPoints(e.skinPart);
        auto mesh = r.skins.value(s.parts.at(e.skinPart).uid.toString());
        p.setPen(Qt::NoPen);
        for (int i = 0; i < points.size(); i++) {
            if (!rigVisible(r.root.map(points.at(i))))
                continue;
            float w = mesh.value(i).value(r.bones.at(e.bone).id);
            p.setBrush(QColor::fromHsvF((1 - qBound(0.f, w, 1.f)) * .6667, .96, 1));
            p.drawEllipse(screen(r.root.map(points.at(i))), 3, 3);
        }
        return;
    }
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < r.bones.size(); i++) {
            auto &b = r.bones.at(i);
            bool on = i == e.bone;
            if (!b.visible || int(on) != pass)
                continue;
            V a = bonePoint(2 * i), z = bonePoint(2 * i + 1);
            QPointF x = screen(a), y = screen(z), delta = y - x;
            QColor color = b.locked                                        ? "#84858d"
                           : on                                            ? "#ffc05e"
                           : b.controller && e.rigMode == 2                ? "#61e3af"
                           : e.hasBone() && r.bones.at(e.bone).parent == i ? "#e9aaf9"
                           : b.parent == e.bone                            ? "#8ad0ff"
                                                                           : "#e6e8ed";
            if (b.parent >= 0 && !b.joined && rigVisible(a) && r.bones.at(b.parent).visible) {
                p.setPen(QPen(QColor(230, 230, 230, 100), 1, Qt::DotLine));
                p.drawLine(x, screen(bonePoint(2 * b.parent + 1)));
            }
            if (rigVisible((a + z) / 2)) {
                QPointF side(-delta.y(), delta.x());
                side /= qMax(1., QLineF(x, y).length());
                int w = e.boneStyle == 2 ? 11 : e.boneStyle == 3 ? 2 : 5;
                if (e.boneStyle == 1) {
                    auto c = x + delta * .28;
                    p.setPen(QPen(color, 1.7));
                    p.setBrush(color.darker(180));
                    p.drawPolygon(QPolygonF{x, c + side * 6, y, c - side * 6});
                    p.drawLine(x, y);
                } else {
                    p.setPen(QPen(QColor("#222429"), w + 3, Qt::SolidLine, Qt::RoundCap));
                    p.drawLine(x, y);
                    p.setPen(QPen(color, w, Qt::SolidLine, Qt::RoundCap));
                    p.drawLine(x, y);
                    if (e.boneStyle == 2) {
                        p.setPen(QPen(color.darker(145), 3));
                        p.drawLine(x + side * 3, y + side * 3);
                    }
                }
            }
            for (int k = 0; k < 2; k++) {
                if (!rigVisible(k ? z : a))
                    continue;
                auto pt = k ? y : x;
                bool chosen = (on && e.endpoint == k) || e.joints.contains(i * 2 + k);
                p.setPen(QPen(QColor("#181a1f"), 2));
                p.setBrush(chosen ? QColor("#ffae36") : color);
                int rad = chosen ? 7 : 5;
                p.drawEllipse(pt, rad, rad);
                if (k && (e.boneStyle == 3 || (b.controller && e.rigMode == 2))) {
                    p.setPen(QPen(color, 2));
                    p.setBrush(Qt::NoBrush);
                    p.drawEllipse(pt, 11, 11);
                }
            }
        }
    if ((e.hasBone() || e.scope) && e.rigMode != 1 && !e.drawing) {
        pivotPoint = e.scope
                         ? r.root.map(r.pivot)
                         : bonePoint(e.bone * 2 + (e.tool == Move && e.rigMode == 0 ? e.endpoint : 0));
        origin = screen(pivotPoint);
        M basis;
        if (local && !e.scope && e.hasBone()) {
            auto &b = r.bones.at(e.bone);
            basis.rotate(QQuaternion::fromRotationMatrix(boneWorld.at(e.bone).normalMatrix()));
            if ((b.b - b.a).length() > .001)
                basis.rotate(QQuaternion::rotationTo(V(0, 1, 0), b.b - b.a));
        }
        if (e.tool == Move || e.tool == Rotate || e.tool == Scale)
            drawAxes(p, basis);
        if (drag == 10 && e.tool == Rotate) {
            p.setPen(Qt::white);
            p.drawText(origin + QPointF(14, -16), QString::number(qRound(degrees)) + "°");
        }
        if (drag != 10)
            axisBasis = basis;
    }
    p.setPen(QColor("#eeeeee"));
    auto title = e.scope ? QStringList{"", "Solo esqueleto", "Personaje completo", "Origen"}[e.scope]
                 : e.hasBone() ? r.bones.at(e.bone).name
                               : QString("Añade un hueso o elige una plantilla");
    p.drawText(14, 23, title);
    cube(p);
}
void rigPress(QMouseEvent *ev) {
    auto &r = s.rig;
    if (e.guide >= 0) {
        V at = e.guideSide ? e.landmarks.value(e.guide) : r.pivot;
        V pos = at + r.root.inverted().mapVector(unproject(start - screen(r.root.map(at))));
        if (e.guideSide) {
            auto previous = r.root.map(at);
            previous.setZ(r.root.map(pos).z());
            pos = r.root.inverted().map(previous);
        }
        e.landmarks[e.guide] = pos;
        if (!e.guideSide) {
            e.guideSide = true;
            s.angle = 90;
            e.refresh();
            e.rigHint();
        } else
            e.guideNext();
        return;
    }
    if (e.weightPaint) {
        if (!e.canBone() || e.skinPart < 0 || e.skinPart >= s.parts.size() ||
            s.parts.at(e.skinPart).locked)
            return;
        e.begin("Pintar pesos");
        drag = 12;
        rigMove(start);
        return;
    }
    int j = nearJoint(start), i = j < 0 ? nearSegment(start) : j / 2;
    if (e.rigMode == 2 && e.tool == IK && j >= 0) {
        // At a shared joint aim for the proximal bone ending there.
        if (!(j % 2) && r.bones.at(i).joined && r.bones.at(i).parent >= 0) {
            i = r.bones.at(i).parent;
            j = 2 * i + 1;
        }
    }
    if (e.rigMode == 1) {
        if (e.binding) {
            int k = pick(start);
            if (k >= 0) {
                if (e.pendingLinks.contains(k))
                    e.pendingLinks.remove(k);
                else
                    e.pendingLinks.insert(k);
                e.rigPanel();
                update();
            }
        } else if (i >= 0)
            e.chooseBone(i);
        return;
    }
    if (e.drawing) {
        e.begin("Dibujar hueso");
        int parent = j < 0 ? -1 : j % 2 ? i : r.bones.at(i).joined ? r.bones.at(i).parent : i;
        V a = j >= 0 ? r.root.inverted().map(bonePoint(j))
                     : r.pivot +
                           r.root.inverted().mapVector(unproject(start - screen(r.root.map(r.pivot))));
        e.bone = r.add("", a, a, parent, j >= 0 && (j % 2 || r.bones.at(i).joined));
        e.endpoint = 1;
        e.drawing = false;
        e.joints.clear();
        drag = 11;
        grip = a;
        e.rigPanel();
        return;
    }
    axisHit = hit(start);
    if (e.scope && axisHit < 0 && e.tool != Rotate)
        axisHit = 3;
    if (axisHit < 0 && !e.scope) {
        if (i < 0) {
            int k = pick(start);
            if (k >= 0)
                i = r.byId(r.links.value(s.parts.at(k).uid.toString()));
            if (i < 0)
                return;
        }
        if (ev->modifiers() & Qt::ShiftModifier) {
            if (e.hasBone())
                e.joints.insert(2 * e.bone + e.endpoint);
            int idx = j < 0 ? i * 2 + 1 : j;
            if (e.joints.contains(idx))
                e.joints.remove(idx);
            else
                e.joints.insert(idx);
            update();
            return;
        }
        e.joints.clear();
        e.endpoint = j < 0 ? 1 : j % 2;
        e.chooseBone(i);
        if (e.tool == Rotate || e.tool == Scale || e.tool == Pick)
            return;
        axisHit = 3;
    }
    if (axisHit < 0 || (!e.scope && !e.canBone()))
        return;
    savedRig = r;
    if (!e.scope) {
        auto &b = r.bones.at(e.bone);
        grip = e.endpoint ? b.b : b.a;
        auto m = boneWorld.value(e.bone, r.root);
        pivotPoint = m.map(b.a);
        if (e.rigMode == 2)
            grip = r.root.inverted().map(m.map(b.b));
    } else
        pivotPoint = r.root.map(r.pivot);
    origin = screen(pivotPoint);
    e.begin(e.rigMode == 2 ? "Posar personaje" : e.scope == 2 ? "Mover personaje" : "Ajustar esqueleto");
    drag = 10;
}
void rigMove(QPointF pt) {
    auto &r = s.rig;
    auto delta = pt - start;
    if (drag == 12) {
        if (!e.canBone() || e.skinPart < 0 || e.skinPart >= s.parts.size())
            return;
        auto points = s.bindPoints(e.skinPart);
        auto &skin = r.skins[s.parts.at(e.skinPart).uid.toString()];
        skin.resize(points.size());
        for (int i = 0; i < points.size(); ++i)
            if (rigVisible(r.root.map(points.at(i))) &&
                QLineF(pt, screen(r.root.map(points.at(i)))).length() <= e.weightRadius) {
                auto &w = skin[i];
                QString id = r.bones.at(e.bone).id;
                if (w.empty() && r.bones.size() > 1)
                    w[r.bones.at(e.bone == 0 ? 1 : 0).id] = 1;
                Rig::assign(
                    w, id,
                    QApplication::keyboardModifiers() & Qt::ShiftModifier ? 0 : e.brushWeight / 100.f);
            }
        e.updateViews();
        return;
    }
    if (drag == 11) {
        r.joint(e.bone, true, grip + r.root.inverted().mapVector(unproject(delta)), false);
        update();
        return;
    }
    if (drag != 10 || !e.dragging)
        return;
    r = savedRig;
    V motion = unproject(delta);
    V dir = axisBasis.mapVector(axis(axisHit < 3 ? axisHit : 0)).normalized();
    auto projection = project(dir);
    float length = std::hypot(projection.x(), projection.y());
    float pixels = length > 1 ? QPointF::dotProduct(delta, projection) / length : -delta.y();
    if (axisHit < 3)
        motion = dir * (pixels / qMax(1.f, length));
    if (snap)
        for (int i = 0; i < 3; i++)
            motion[i] = round(motion[i] * 10) / 10;
    auto inv = r.root.inverted();
    V step = inv.mapVector(motion);
    V factor(1, 1, 1);
    if (e.tool == Scale) {
        float amount =
            qBound(.05f, float(exp((axisHit == 3 ? delta.x() - delta.y() : pixels) / 90.)), 20.f);
        if (axisHit == 3)
            factor *= amount;
        else
            factor[axisHit] = amount;
    }
    degrees = QLineF(origin, start).angleTo(QLineF(origin, pt));
    if (degrees > 180)
        degrees -= 360;
    float depth = cam.mapVector(dir).z();
    if (fabs(depth) < .09)
        degrees = delta.x() - delta.y();
    else if (depth < 0)
        degrees = -degrees;
    if (snap)
        degrees = round(degrees / 15) * 15;
    M transform;
    transform.translate(pivotPoint);
    if (e.tool == Rotate)
        transform.rotate(degrees, dir);
    else if (e.tool == Scale) {
        transform *= axisBasis;
        transform.scale(factor);
        transform *= axisBasis.inverted();
    } else
        transform.translate(motion);
    transform.translate(-pivotPoint);
    if (e.scope) {
        if (e.scope == 1)
            r.transform(inv * transform * r.root);
        if (e.scope == 2)
            r.root = transform * r.root;
        if (e.scope == 3)
            r.pivot += step;
    } else if (e.canBone()) {
        int i = e.bone;
        auto &b = r.bones[i];
        if (e.rigMode == 0) {
            if (e.tool == Scale || e.tool == Rotate)
                r.joint(i, true, (inv * transform * r.root).map(b.b), e.rigSymmetry);
            else {
                auto selected = e.joints;
                selected.insert(i * 2 + e.endpoint);
                for (int k : selected)
                    if (savedRig.valid(k / 2)) {
                        auto &old = savedRig.bones.at(k / 2);
                        r.joint(k / 2, k % 2, (k % 2 ? old.b : old.a) + step, e.rigSymmetry);
                    }
            }
        } else {
            auto clip = s.clip;
            int f = e.frame;
            auto t = b.sample(clip, f);
            M parent = r.valid(b.parent) ? r.deltas(clip, f).at(b.parent) : M();
            auto basis = parent.inverted();
            if (e.tool == Move && b.joined && r.valid(b.parent)) {
                r.solve(b.parent, inv.map(pivotPoint) + step, clip, f, e.autoKey);
            } else if (e.tool == IK)
                r.solve(i, grip + step, clip, f, e.autoKey);
            else {
                QQuaternion turn;
                if (e.tool == Scale)
                    t.size *= factor;
                else if (e.tool == Rotate)
                    turn = QQuaternion::fromAxisAndAngle(
                        basis.mapVector(inv.mapVector(dir)).normalized(), degrees);
                else if (e.tool == Move && !b.joined)
                    t.pos += basis.mapVector(step);
                else {
                    V initial = grip - inv.map(pivotPoint);
                    if (initial.length() > .001 && (initial + step).length() > .001)
                        turn = QQuaternion::rotationTo(basis.mapVector(initial),
                                                       basis.mapVector(initial + step));
                }
                if (!turn.isIdentity())
                    t.rot = (turn * QQuaternion::fromEulerAngles(t.rot)).toEulerAngles();
                b.put(clip, f, t.data(), e.autoKey);
            }
            if (e.rigSymmetry) {
                J changed;
                for (int k = 0; k < r.bones.size(); ++k)
                    if (r.opposite(k) >= 0 && r.bones.at(k) != savedRig.bones.at(k))
                        changed[r.bones.at(k).id] = r.bones.at(k).sample(clip, f).data();
                r.paste(changed, clip, f, e.autoKey, true);
            }
        }
    }
    e.updateViews();
}
