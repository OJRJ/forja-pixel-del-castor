#pragma once
// Drive the same focused canvas and window actions as the desktop application.
static int regression(Studio &w) {
    auto v = w.model;
    w.activateWindow();
    v->setFocus();
    qApp->processEvents();
    auto press = [&](int key, Qt::KeyboardModifiers mods = {}) {
        QKeyEvent down(QEvent::KeyPress, key, mods), up(QEvent::KeyRelease, key, mods);
        QApplication::sendEvent(v, &down);
        QApplication::sendEvent(v, &up);
        qApp->processEvents();
    };
    auto undo = [&] { press(Qt::Key_Z, Qt::ControlModifier); };
    auto redo = [&] { press(Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier); };
    auto gesture = [&](int id, Tool tool, bool cancel = false, bool click = false) {
        w.select(id);
        w.setTool(tool);
        qApp->processEvents();
        v->repaint();
        QPointF a = v->origin;
        if (tool == Rotate) {
            bool found = false;
            for (int y = 0; y < v->height() && !found; y++)
                for (int x = 0; x < v->width(); x++)
                    if (v->hit(QPoint(x, y)) == 2) {
                        a = QPoint(x, y);
                        found = true;
                        break;
                    }
            if (!found)
                return false;
        }
        auto mouse = [&](QEvent::Type type, QPointF pt) {
            QMouseEvent ev(type, pt, v->mapToGlobal(pt.toPoint()),
                           type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                           type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
                           Qt::NoModifier);
            QApplication::sendEvent(v, &ev);
        };
        mouse(QEvent::MouseButtonPress, a);
        if (!click)
            for (int k = 1; k <= 8; k++)
                mouse(QEvent::MouseMove, a + QPointF(k * 5, k));
        if (cancel)
            press(Qt::Key_Escape);
        mouse(QEvent::MouseButtonRelease, a + QPointF(40, 8));
        qApp->processEvents();
        return true;
    };
    int test = 0;
    for (auto pair : QList<QPair<int, Tool>>{{2, Move}, {10, Rotate}, {3, Scale}}) {
        auto before = w.s;
        int count = w.stack.count();
        test++;
        if (!gesture(pair.first, pair.second) || w.s == before || w.stack.count() != count + 1)
            return 10 + test;
        auto after = w.s;
        undo();
        if (w.s != before)
            return 20 + test;
        redo();
        if (w.s != after)
            return 30 + test;
        qInfo() << "ABC" << test << "OK";
    }
    QList<Scene> steps{w.s};
    for (auto t : {Move, Rotate, Scale}) {
        if (!gesture(2, t) || w.s == steps.last())
            return 40;
        steps << w.s;
    }
    for (int i = 2; i >= 0; i--) {
        undo();
        if (w.s != steps[i])
            return 41;
    }
    for (int i = 1; i <= 3; i++) {
        redo();
        if (w.s != steps[i])
            return 42;
    }
    qInfo() << "D OK";
    auto before = w.s;
    w.select(2);
    w.erase();
    qApp->processEvents();
    if (w.s.parts.size() != before.parts.size() - 1)
        return 50;
    undo();
    if (w.s != before)
        return 51;
    qInfo() << "E OK";
    w.tabs->setCurrentIndex(2);
    w.tick(3);
    gesture(2, Move);
    auto keyed = w.s;
    if (!keyed.parts[2].keys.value("Walk").toObject().contains("3") || w.stack.canRedo())
        return 60;
    w.tick(6);
    undo();
    if (w.s != before || w.frame != 3)
        return 61;
    redo();
    if (w.s != keyed || w.frame != 3)
        return 62;
    int count = w.stack.count();
    gesture(2, Move, true);
    gesture(2, Move, false, true);
    if (w.s != keyed || w.stack.count() != count)
        return 63;
    qInfo() << "F + Escape + no-op + branching OK";
    w.tabs->setCurrentIndex(3);
    w.select(2);
    w.layoutMode->setCurrentIndex(7);
    qApp->processEvents();
    auto uv = w.uv;
    uv->setFocus();
    w.brush = Qt::red;
    w.radius = 7;
    QPointF at = uv->area().center();
    auto uvMouse = [&](QEvent::Type type) {
        QMouseEvent ev(type, at, uv->mapToGlobal(at.toPoint()), Qt::LeftButton,
                       type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton,
                       Qt::NoModifier);
        QApplication::sendEvent(uv, &ev);
    };
    auto uvBase = w.s;
    uvMouse(QEvent::MouseButtonPress);
    uvMouse(QEvent::MouseButtonRelease);
    qApp->processEvents();
    if (w.s == uvBase || w.s.render(0, 0) == uvBase.render(0, 0))
        return 70;
    auto uvPaint = w.s;
    auto shortcut = [&](Qt::KeyboardModifiers mods) {
        QKeyEvent e(QEvent::KeyPress, Qt::Key_Z, mods);
        QApplication::sendEvent(uv, &e);
        qApp->processEvents();
    };
    shortcut(Qt::ControlModifier);
    if (w.s != uvBase)
        return 71;
    shortcut(Qt::ControlModifier | Qt::ShiftModifier);
    if (w.s != uvPaint)
        return 72;
    qInfo() << "UV editing and shortcuts OK";
    w.select(2);
    qApp->processEvents();
    auto toggle = [&](QString name) {
        auto box = w.properties->widget()->findChild<QCheckBox *>(name);
        if (!box || !box->isEnabled())
            return false;
        box->click();
        qApp->processEvents();
        return true;
    };
    if (!toggle("showPieceOutline") || w.s.parts.at(2).outlineEnabled)
        return 88;
    if (!toggle("showOutlines") || w.s.outline)
        return 89;
    w.history(true);
    qApp->processEvents();
    if (!w.s.outline || w.s.parts.at(2).outlineEnabled)
        return 90;
    w.history(true);
    qApp->processEvents();
    if (!w.s.parts.at(2).outlineEnabled)
        return 91;
    auto switchLook = [&](int i) {
        auto btn = w.properties->widget()->findChild<QToolButton *>("spriteLook" + QString::number(i));
        if (!btn)
            return false;
        btn->click();
        qApp->processEvents();
        qApp->processEvents();
        return w.s.look == i;
    };
    auto classic = w.s.render(w.frame, w.s.angle);
    if (!switchLook(1) || w.s.render(w.frame, w.s.angle) == classic)
        return 92;
    auto woodland = w.s;
    if (!switchLook(2) || !w.s.castShadow ||
        w.s.render(w.frame, w.s.angle) == woodland.render(w.frame, w.s.angle))
        return 93;
    if (!toggle("groundShadow") || w.s.castShadow)
        return 94;
    undo();
    if (!w.s.castShadow)
        return 95;
    undo();
    if (w.s != woodland)
        return 96;
    redo();
    if (w.s.look != 2 || !w.s.castShadow)
        return 97;
    if (!switchLook(0) || w.s.render(w.frame, w.s.angle) != classic)
        return 98;
    return 0;
}
