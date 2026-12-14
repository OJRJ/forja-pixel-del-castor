#pragma once
static int testRig(Studio &w) {
    auto canvas = w.model;
    auto &s = w.s;
    auto &r = s.rig;
    QTemporaryDir dir;
    auto flush = [&] {
        qApp->processEvents();
        qApp->processEvents();
        canvas->repaint();
    };
    auto mouse = [&](QEvent::Type type, QPointF pt) {
        Qt::MouseButtons buttons = type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton;
        QMouseEvent ev(type, pt, canvas->mapToGlobal(pt),
                       type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, buttons,
                       Qt::NoModifier);
        QApplication::sendEvent(canvas, &ev);
        flush();
    };
    auto press = [&](int key, Qt::KeyboardModifiers mods = {}) {
        canvas->setFocus();
        QKeyEvent a(QEvent::KeyPress, key, mods), b(QEvent::KeyRelease, key, mods);
        QApplication::sendEvent(canvas, &a);
        QApplication::sendEvent(canvas, &b);
        flush();
    };
    auto undo = [&] { press(Qt::Key_Z, Qt::ControlModifier); };
    auto redo = [&] { press(Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier); };
    auto drag = [&](QPointF from, QPointF diff, bool cancel = false) {
        mouse(QEvent::MouseButtonPress, from);
        mouse(QEvent::MouseMove, from + diff * .5);
        mouse(QEvent::MouseMove, from + diff);
        if (cancel)
            press(Qt::Key_Escape);
        mouse(QEvent::MouseButtonRelease, from + diff);
    };
    w.activateWindow();
    w.tabs->setCurrentIndex(5);
    s.pitch = 0;
    s.angle = 0;
    flush();
    auto image = s.render(0, 0);
    Rig base = r;
    if (r.bones.size() < 22)
        return 101;
    int shoulder = r.index("Hombro I"), arm = r.index("Brazo I"), hand = r.index("Mano I");
    if (shoulder < 0 || arm < 0 || hand < 0)
        return 102;
    w.scope = 1;
    w.setTool(Move);
    flush();
    int count = w.stack.index();
    drag(canvas->origin, {18, -22});
    if (r.bones.at(arm).a == base.bones.at(arm).a || s.render(0, 0) != image ||
        w.stack.index() != count + 1)
        return 103;
    Rig shifted = r;
    undo();
    if (r != base)
        return 104;
    redo();
    if (r != shifted)
        return 105;
    undo();
    w.scope = 2;
    flush();
    drag(canvas->origin, {23, 0});
    if (s.render(0, 0) == image || r.root.isIdentity())
        return 106;
    undo();
    w.scope = 0;
    w.setTool(Joint);
    w.chooseBone(shoulder);
    flush();
    auto joint = [&](int i) { return canvas->screen(canvas->bonePoint(2 * i + 1)); };
    drag(joint(shoulder), {0, -19}, true);
    if (r != base || w.stack.index() != count)
        return 107;
    w.rigSymmetry = true;
    drag(joint(shoulder), {0, -16});
    if (r.bones.at(shoulder).b == base.bones.at(shoulder).b ||
        r.bones.at(arm).a != r.bones.at(shoulder).b ||
        r.bones.at(r.opposite(arm)).a != r.reflect(r.bones.at(arm).a) || image != s.render(0, 0))
        return 108;
    undo();
    w.rigSymmetry = false;
    w.chooseBone(arm);
    w.setTool(Scale);
    flush();
    float len = (r.bones.at(arm).a - r.bones.at(arm).b).length();
    drag(canvas->origin, {20, 0});
    if ((r.bones.at(arm).a - r.bones.at(arm).b).length() <= len || s.render(0, 0) != image)
        return 109;
    undo();
    w.chooseBone(r.index("Punta de cola"));
    int tail = w.bone;
    w.rigAdd(true);
    flush();
    if (r.bones.last().parent != tail || r.bones.last().a != r.bones.at(tail).b)
        return 110;
    undo();
    w.setTool(Joint);
    w.drawing = true;
    flush();
    drag(joint(hand), {-25, -10});
    if (r.bones.last().parent != hand)
        return 111;
    undo();
    w.rigModeChanged(1);
    w.chooseBone(arm);
    flush();
    w.binding = true;
    QPointF face = canvas->center(2);
    for (int off = 0; off < 120 && canvas->pick(face) != 2; off++)
        face -= QPointF(0, 1);
    if (canvas->pick(face) != 2)
        return 132;
    mouse(QEvent::MouseButtonPress, face);
    mouse(QEvent::MouseButtonRelease, face);
    if (!w.pendingLinks.contains(2))
        return 112;
    w.bindPieces(arm, w.pendingLinks);
    flush();
    if (r.links.value(s.parts.at(2).uid.toString()) != r.bones.at(arm).id)
        return 113;
    undo();
    if (r != base)
        return 114;
    w.rigModeChanged(2);
    w.switchClip("Paso", 8);
    w.chooseBone(arm);
    w.setTool(Joint);
    flush();
    auto still = s.render(0, 0);
    drag(joint(arm), {-38, -33});
    if (still == s.render(0, 0) || r.bones.at(arm).keys.empty())
        return 115;
    w.rigPose(4);
    flush();
    if (r.bones.at(r.opposite(arm)).sample("Paso", 0).rot.length() < 1)
        return 116;
    undo();
    undo();
    if (r != base)
        return 117;
    w.chooseBone(hand);
    w.setTool(IK);
    flush();
    V old = canvas->bonePoint(hand * 2 + 1);
    QPointF shift(-18, -20);
    drag(joint(hand), shift);
    auto end = canvas->bonePoint(hand * 2 + 1);
    if ((end - old - canvas->unproject(shift)).length() >= canvas->unproject(shift).length() ||
        r.bones.at(arm).keys.isEmpty())
        return 118;
    undo();
    if (r != base)
        return 119;
    qInfo() << "Rig: selection, move, cancel, joints, length, tail, binding, FK, IK, mirror and "
               "keyboard history passed";
    for (int t = 0; t < 8; t++) {
        Scene example = s;
        example.generateRig(t);
        Rig reload;
        if (example.rig.bones.empty() || !reload.read(example.rig.json()))
            return 120;
    }
    Scene guide = s;
    guide.guided(
        {{0, {0, -1, 0}}, {1, {0, 0, 0}}, {3, {0, 1, 0}}, {14, {0, -1, -.1f}}, {15, {0, -1, -2}}});
    if (guide.rig.bones.size() != 5 || guide.rig.bones.at(2).parent != 1)
        return 121;
    auto id = s.parts.at(2).uid.toString();
    w.rigChange("Test skin", [&] {
        r.autoSkin(id, s.bindPoints(2));
        r.smooth(id, s.parts.at(2).mesh.indices);
        r.mirrorSkin(id, s.bindPoints(2));
    });
    for (auto &weights : r.skins.value(id)) {
        float sum = 0;
        for (auto n : weights)
            sum += n;
        if (fabs(sum - 1) > .0001)
            return 122;
    }
    undo();
    if (r != base)
        return 123;
    w.rigModeChanged(1);
    w.skinPart = 2;
    w.weightPaint = true;
    w.chooseBone(arm);
    flush();
    auto a = canvas->screen(s.bindPoints(2).first());
    drag(a, {8, 0});
    if (r.skins.value(id).empty() || r.skins.value(id).first().value(r.bones.at(arm).id) < .99)
        return 124;
    undo();
    if (r != base)
        return 125;
    w.weightPaint = false;
    w.rigModeChanged(2);
    w.autoKey = true;
    for (int f : {0, 2, 4, 6, 7}) {
        w.tick(f);
        for (auto name : QStringList{"Brazo I", "Brazo D", "Pierna I", "Pierna D", "Base de cola"}) {
            int i = r.index(name);
            float amount = (f == 0 || f == 7 ? 0
                            : f == 2         ? 1
                            : f == 6         ? -1
                                             : 0) *
                           (name.endsWith(" I") ? 1 : -1);
            V turn(name.startsWith("Brazo") ? amount * 38 : -amount * 26, 0, 0);
            if (name == "Base de cola")
                turn = V(0, amount * 18, 0);
            w.rigKey(i, f, Pose{{}, turn, {1, 1, 1}}.data());
        }
        w.rigKeys(false, true);
    }
    r.library["Zancada"] = r.snapshot("Paso", 2);
    w.tick(2);
    w.sync();
    flush();
    if (s.render(0, 0) == s.render(1, 0) || s.render(1, 0) == s.render(2, 0))
        return 126;
    w.toggle();
    QEventLoop loop;
    QTimer::singleShot(365, &loop, &QEventLoop::quit);
    loop.exec();
    w.stop();
    if (w.frame == 2 || !w.pixel->isVisible())
        return 127;
    auto path = qEnvironmentVariable("RIG_SAMPLE", dir.path());
    QDir().mkpath(path);
    QFile file(path + "/Castor-Rig.ps3d");
    if (!file.open(QFile::WriteOnly))
        return 128;
    file.write(QJsonDocument(s.json()).toJson(QJsonDocument::Compact));
    file.close();
    Scene loaded;
    if (!file.open(QFile::ReadOnly) || !loaded.read(QJsonDocument::fromJson(file.readAll()).object()))
        return 129;
    if (!loaded.exportSheet(path, false).isEmpty())
        return 130;
    QImage sheet(path + "/Paso.png");
    for (int i = 0; i < 8; i++) {
        auto expected = s.render(i, 0);
        if (loaded.render(i, 0) != expected ||
            sheet.copy(i * s.res, 0, s.res, s.res).convertToFormat(QImage::Format_ARGB32) != expected)
            return 131;
    }
    w.tick(2);
    flush();
    if (qEnvironmentVariableIsSet("RIG_SAMPLE")) {
        w.grab().save(path + "/Pose.png");
        w.rigModeChanged(0);
        w.chooseBone(shoulder);
        flush();
        w.grab().save(path + "/Rigging.png");
    }
    auto click = [&](QString title) {
        for (auto button : w.properties->widget()->findChildren<QPushButton *>())
            if (button->text() == title && button->isEnabled()) {
                button->click();
                flush();
                return true;
            }
        return false;
    };
    w.rigModeChanged(0);
    w.chooseBone(shoulder);
    flush();

    if (!click("Conservar copia del rig"))
        return 133;
    w.rigTemplate(0);
    flush();
    if (r.animated() || !click("Adaptar animaciones de la copia") || !r.animated() ||
        s.render(2, 0) != loaded.render(2, 0))
        return 134;
    if (!click("Recuperar copia") || s.render(2, 0) != loaded.render(2, 0))
        return 135;
    w.chooseBone(arm);
    w.setTool(Rotate);
    flush();
    QPointF ring;
    for (int y = 0; y < canvas->height() && ring.isNull(); y += 2)
        for (int x = 0; x < canvas->width(); x += 2)
            if (canvas->hit({double(x), double(y)}) == 2) {
                ring = QPointF(x, y);
                break;
            }
    auto oldArm = r.bones.at(arm).b;
    if (ring.isNull())
        return 136;
    auto offset = ring - canvas->origin;
    drag(ring, QPointF(-offset.y(), offset.x()) * .6);
    if (r.bones.at(arm).b == oldArm)
        return 137;
    undo();
    if (r.bones.at(arm).b != oldArm)
        return 138;
    auto originalRig = r;
    if (!click("Dividir") || r.bones.size() != originalRig.bones.size() + 1)
        return 139;
    undo();
    if (r != originalRig)
        return 140;
    w.chooseBone(arm);
    flush();
    if (!click("Separar articulación") || r.bones.at(arm).joined)
        return 141;
    undo();
    if (r != originalRig)
        return 142;
    auto before = s;
    if (!click("Crear esqueleto guiado"))
        return 143;
    auto clickAt = [&](QPointF p) {
        mouse(QEvent::MouseButtonPress, p);
        mouse(QEvent::MouseButtonRelease, p);
    };
    clickAt(canvas->screen({0, -.5, 0}));
    if (!w.guideSide || s.angle != 90)
        return 144;
    clickAt(canvas->screen({0, -.4, .26}));
    if (w.guide != 1 || fabs(w.landmarks.value(0).z() - .26) > .02 ||
        fabs(w.landmarks.value(0).y() + .5) > .02)
        return 145;
    press(Qt::Key_Escape);
    if (w.guide >= 0 || s != before)
        return 146;
    w.rigModeChanged(2);
    w.chooseBone(hand);
    w.autoKey = false;
    w.tick(3);
    flush();
    auto pose = r.snapshot(s.clip, 3);
    auto oldKeys = r.bones.at(hand).keys;
    drag(joint(hand), {-13, -15});
    if (pose == r.snapshot(s.clip, 3) || oldKeys != r.bones.at(hand).keys)
        return 147;
    w.rigKeys(false, true);
    flush();
    if (!r.bones.at(hand).keys.value(s.clip).toObject().contains("3"))
        return 148;
    undo();
    undo();
    if (r != originalRig)
        return 149;
    auto previous = s.json();
    previous.remove("rig");
    previous.remove("rigBackup");
    Scene compatible;
    if (!compatible.read(previous) || !compatible.rig.bones.empty())
        return 150;
    Rig bounds;
    int k = bounds.add("Control", {}, {0, 1, 0});
    bounds.bones[k].limit = 30;
    bounds.bones[k].put("X", 0, Pose{{}, {0, 0, 90}, {1, 1, 1}}.data());
    if (fabs(bounds.bones.at(k).sample("X", 0).rot.z() - 30) > .01)
        return 151;
    qInfo() << "Rig: transfer, rotation rings, split, disconnect, guide events, manual recording and "
               "limits passed";
    qInfo() << "Rig: templates, guide, weights, walk, interpolated playback, save/reload and sprite "
               "export passed";
    return 0;
}
