#include "checks.h"
#include "tracks.h"
#include "uvview.h"
#include "viewport.h"
#include <QtConcurrent>

using Fn = std::function<void()>;
static QIcon glyph(int id) {
    QPixmap pm(72, 72);
    pm.setDevicePixelRatio(3);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#e6e6e6"), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto line = [&](int x, int y, int a, int b) { p.drawLine(x, y, a, b); };
    switch (id) {
    case Pick:
        p.drawPolygon(QPolygon{{5, 3}, {20, 13}, {13, 14}, {9, 21}});
        break;
    case Move:
        for (int j = 0; j < 4; j++) {
            line(12, 12, 12, 2);
            line(12, 2, 9, 5);
            line(12, 2, 15, 5);
            p.translate(12, 12);
            p.rotate(90);
            p.translate(-12, -12);
        }
        break;
    case Rotate:
        p.drawArc(4, 4, 16, 16, 20 * 16, 275 * 16);
        line(20, 4, 20, 10);
        line(20, 10, 14, 10);
        break;
    case Scale:
        p.drawRect(4, 14, 6, 6);
        p.drawRect(14, 4, 6, 6);
        line(10, 14, 14, 10);
        break;
    case Vertex:
    case Edge:
    case Face: {
        if (id == Face)
            p.setBrush(QColor("#999999"));
        p.drawPolygon(QPolygon{{4, 8}, {16, 4}, {20, 16}, {8, 20}});
        if (id == Vertex) {
            p.setBrush(Qt::white);
            p.drawEllipse(QPoint(4, 8), 3, 3);
        }
        if (id == Edge) {
            p.setPen(QPen(Qt::white, 4));
            line(4, 8, 16, 4);
        }
        break;
    }
    case Joint:
    case IK:
        p.drawEllipse(QPoint(6, 18), 3, 3);
        p.drawEllipse(QPoint(18, 6), 2, 2);
        line(5, 15, 16, 5);
        line(9, 19, 19, 8);
        if (id == IK)
            line(6, 18, 3, 5);
        break;
    case Pen:
        p.drawPolygon(QPolygon{{4, 20}, {5, 14}, {16, 3}, {21, 8}, {10, 19}});
        line(6, 14, 10, 18);
        break;
    case Erase:
        p.drawPolygon(QPolygon{{3, 14}, {14, 3}, {21, 10}, {11, 20}, {9, 20}});
        line(7, 10, 14, 17);
        break;
    case Restore:
        p.drawArc(5, 5, 14, 14, 0, 260 * 16);
        line(5, 5, 5, 12);
        line(5, 12, 11, 12);
        break;
    case 12:
        line(12, 4, 12, 20);
        line(4, 12, 20, 12);
        break;
    case 13:
        p.drawEllipse(2, 6, 20, 12);
        p.drawEllipse(9, 9, 6, 6);
        break;
    case 14:
        p.drawRect(5, 10, 14, 11);
        p.drawArc(8, 2, 8, 15, 0, 180 * 16);
        break;
    case 15:
        p.drawPolygon(QPolygon{{3, 7}, {12, 2}, {21, 7}, {21, 17}, {12, 22}, {3, 17}});
        line(3, 7, 12, 12);
        line(12, 12, 21, 7);
        line(12, 12, 12, 22);
        break;
    case 17:
    case 18: {
        if (id == 18) {
            p.translate(24, 0);
            p.scale(-1, 1);
        }
        QPainterPath curve;
        curve.moveTo(4, 9);
        curve.lineTo(14, 9);
        curve.cubicTo(22, 9, 22, 19, 14, 19);
        curve.lineTo(8, 19);
        p.drawPath(curve);
        line(4, 9, 9, 4);
        line(4, 9, 9, 14);
        break;
    }
    case 19:
        p.drawRect(4, 3, 16, 18);
        line(12, 8, 12, 16);
        line(8, 12, 16, 12);
        break;
    case 20:
        p.drawRect(3, 3, 18, 18);
        p.drawRect(7, 13, 10, 8);
        p.drawRect(8, 3, 8, 5);
        break;
    case 21:
    case 22:
        if (id == 22) {
            p.translate(0, 18);
            p.scale(1, -1);
        }
        line(12, 2, 12, 15);
        line(7, 10, 12, 15);
        line(17, 10, 12, 15);
        if (id == 22) {
            p.translate(0, 18);
            p.scale(1, -1);
        }
        line(4, 16, 4, 21);
        line(4, 21, 20, 21);
        line(20, 21, 20, 16);
        break;
    case 23:
        line(4, 6, 20, 6);
        line(9, 3, 15, 3);
        p.drawRect(6, 6, 12, 15);
        line(10, 10, 10, 17);
        line(14, 10, 14, 17);
        break;
    case 16:
        p.drawPolygon(QPolygon{{3, 5}, {9, 5}, {11, 8}, {21, 8}, {21, 19}, {3, 19}});
        break;
    }
    return QIcon(pm);
}
static QPushButton *button(QBoxLayout *box, QString name, Fn fn, QString tip = {}) {
    auto b = new QPushButton(name);
    box->addWidget(b);
    b->setToolTip(tip.isEmpty() ? name : tip);
    QObject::connect(b, &QPushButton::clicked, b, [fn] { fn(); });
    return b;
}
static QHBoxLayout *row(QBoxLayout *box) {
    auto h = new QHBoxLayout;
    box->addLayout(h);
    h->setSpacing(5);
    return h;
}
static QLabel *label(QBoxLayout *box, QString text) {
    auto l = new QLabel(text);
    l->setWordWrap(true);
    l->setStyleSheet("color:#bcbdbf;padding:3px 0");
    box->addWidget(l);
    return l;
}
struct Scrub : QDoubleSpinBox {
    Editor &e;
    double reset, start;
    int x;
    bool active = false;
    Scrub(Editor &ed, double r) : e(ed), reset(r) {
        lineEdit()->installEventFilter(this);
        setToolTip("Arrastra horizontalmente. Mayús afina. Doble clic restablece.");
    }
    bool eventFilter(QObject *o, QEvent *ev) override {
        if (o == lineEdit()) {
            if (ev->type() == QEvent::MouseButtonDblClick) {
                setValue(reset);
                return true;
            }
            if (ev->type() == QEvent::MouseButtonPress) {
                x = static_cast<QMouseEvent *>(ev)->globalPosition().x();
                start = value();
            }
            if (ev->type() == QEvent::MouseMove) {
                auto m = static_cast<QMouseEvent *>(ev);
                double dx = m->globalPosition().x() - x;
                if (m->buttons() & Qt::LeftButton && (active || fabs(dx) > 3)) {
                    if (!active)
                        e.begin("Transformar");
                    active = true;
                    setValue(start +
                             dx * singleStep() * (m->modifiers() & Qt::ShiftModifier ? .02 : .2));
                    return true;
                }
            }
            if (ev->type() == QEvent::MouseButtonRelease && active) {
                active = false;
                e.finish();
                return true;
            }
        }
        return QDoubleSpinBox::eventFilter(o, ev);
    }
};
#include "rigwidgets.h"
struct Studio : QMainWindow, Editor {
    QStackedWidget *explorers = new QStackedWidget;
    RigTree *rigTree = new RigTree;
    QLineEdit *rigSearch = new QLineEdit;
    QComboBox *modes = new QComboBox, *poses = new QComboBox;
    QWidget *boneActions = new QWidget;
    QPushButton *poseApply = nullptr;
    void setupRig(QBoxLayout *, QBoxLayout *);
    void rigTreeSync();
    void rigInspect(QVBoxLayout *);
    void rigChange(QString, Fn);
    void rigModeChanged(int);
    void rigAdd(bool);
    void rigDelete();
    void rigTemplate(int);
    void rigPose(int);
    UVView *uv = new UVView(*this);
    QToolBar *paintBar = new QToolBar;
    QPushButton *primaryInk = new QPushButton, *secondaryInk = new QPushButton;
    QComboBox *preset = new QComboBox;
    QSpinBox *brushSize = new QSpinBox, *brushOpacity = new QSpinBox;
    void layersPanel(QVBoxLayout *);
    QLabel *tip2d = new QLabel("Lápiz de 1 px   ·   Mayús + clic toma color");
    QList<QWidget *> surfaceTools;
    void updateInk() {
        for (auto w : surfaceTools)
            w->setVisible(surface);
        tip2d->setVisible(!surface);
        primaryInk->setStyleSheet("background:" + brush.name() + ";");
        secondaryInk->setStyleSheet("background:" + secondary.name() + ";");
        preset->setCurrentIndex(effect);
        brushSize->setValue(radius);
        brushOpacity->setValue(opacity);
    }
    Canvas *model = new Canvas(*this, true), *pixel = new Canvas(*this, false);
    Canvas *automatic = new Canvas(*this, false);
    int guideZone = 0;
    Compass *compass = new Compass(*this);
    QSplitter *views = new QSplitter;
    QScrollArea *properties = new QScrollArea, *trackArea = new QScrollArea;
    QDockWidget *left, *right, *bottom;
    Tree *tree = new Tree;
    QLineEdit *search = new QLineEdit;
    QList<QTreeWidgetItem *> items;
    Tracks *tracks = new Tracks(*this);
    QTabBar *tabs = new QTabBar;
    QComboBox *layoutMode = new QComboBox, *library = new QComboBox;
    QCheckBox *advancedMode = new QCheckBox("Avanzado"), *recording = new QCheckBox("Grabar poses");
    QToolBar *bar = new QToolBar;
    QButtonGroup *tools = new QButtonGroup(this);
    QMap<int, QAction *> toolActions;
    QTimer timer;
    QPushButton *play, *maximize;
    QLabel *count = new QLabel, *tip = new QLabel;
    QString path;
    QMap<QString, QAction *> commands;
    QSet<QString> folded;
    QMap<QString, Pose> clipboard;
    bool selectingText() const {
        auto w = QApplication::focusWidget();
        return qobject_cast<QLineEdit *>(w) || qobject_cast<QAbstractSpinBox *>(w);
    }
    bool focusMode = false, pending = false;
    int tutorialStep = -1;
    QSettings prefs{"PixelStudio", "Editor"};
    Studio();
    void sync();
    void inspect();
    void sceneTree();
    void workspaceChanged(int w);
    void layoutViews();
    void setTool(int i);
    void showStart();
    void guideStep(int step);
    void gallery(QVBoxLayout *);
    void paletteEditor(QVBoxLayout *);
    void preview();
    void animatePanel(QVBoxLayout *);
    void createClip();
    void runCommand();
    void importModel();
    void group(bool split);
    void erase();
    void toggle() {
        if (rigging() && rigMode != 2)
            rigModeChanged(2);
        if (timer.isActive())
            stop();
        else {
            playing = true;
            timer.start();
            play->setText("Ⅱ   Pausa");
        }
    }
    void remember() {
        auto list = prefs.value("recent").toStringList();
        list.removeAll(path);
        list.prepend(path);
        prefs.setValue("recent", list.mid(0, 6));
    }
    void requestPanel() {
        if (pending)
            return;
        pending = true;
        QTimer::singleShot(0, this, [this] {
            pending = false;
            inspect();
        });
    }
    void tick(int f) {
        int nextFrame = qBound(0, f, s.frames - 1);
        if (nextFrame != frame && workspace == 3 && !playing)
            model->moving();
        frame = nextFrame;
        count->setText(QString("%1 / %2").arg(frame + 1).arg(s.frames));
        tracks->update();
        if (rigging() && rigMode == 2 && !playing)
            requestPanel();
        updateViews();
    }
    void focusPart() {
        if (rigging()) {
            if (hasBone()) {
                record("Centrar hueso");
                auto &b = s.rig.bones.at(bone);
                M m = rigMode == 2 ? s.rig.deltas(s.clip, frame).at(bone) : M();
                s.target = s.rig.root.map(m.map((b.a + b.b) / 2));
                sync();
            }
            return;
        }
        if (valid()) {
            record();
            s.target = s.matrices(frame)[selected].map(V());
            sync();
        }
    }
    void shape(QString type) {
        record();
        s.add(type);
        selected = s.parts.size() - 1;
        selection.clear();
        sync();
        setTool(Move);
    }
    void paintPart() {
        if (!editable())
            return;
        auto c = QColorDialog::getColor(part().color, this, "Color de la pieza");
        if (c.isValid()) {
            record();
            for (int i : selection)
                if (!s.parts[i].locked)
                    s.parts[i].color = c;
            sync();
        }
    }
    void insert(bool remove) {
        if (rigging()) {
            rigKeys(remove, false);
            return;
        }
        if (!editable())
            return;
        record();
        for (int i : selection)
            key(i, frame, remove ? A{} : s.pose(i, frame).data());
        sync();
    }
    bool discard() {
        return !dirty ||
               QMessageBox::question(this, "Proyecto", "¿Descartar los cambios sin guardar?") ==
                   QMessageBox::Yes;
    }
    void closeEvent(QCloseEvent *e) override {
        if (!discard())
            e->ignore();
    }
    void save(bool as) {
        finish();
        auto dest = as ? QString() : path;
        if (dest.isEmpty())
            dest = QFileDialog::getSaveFileName(this, "Guardar proyecto", "", "Pixel Studio (*.ps3d)");
        if (dest.isEmpty())
            return;
        if (!dest.endsWith(".ps3d"))
            dest += ".ps3d";
        QSaveFile file(dest);
        auto doc = s.json();
        doc["brush"] = J{{"color", brush.name()}, {"secondary", secondary.name()},
                         {"size", radius},        {"opacity", opacity},
                         {"strength", strength},  {"hardness", hardness},
                         {"effect", effect},      {"square", square}};
        auto data = QJsonDocument(doc).toJson(QJsonDocument::Compact);
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
            QMessageBox::warning(this, "Error", file.errorString());
            return;
        }
        stack.setClean();
        dirty = false;
        path = dest;
        remember();
        statusBar()->showMessage(dest);
    }
    bool load(int kind, QString name = {}) {
        J doc;
        Scene next;
        if (kind != 2) {
            next.illustrate(3);
            if (kind == 1)
                next.frameSprite(1);
        }
        if (kind == 1)
            next.beaver();
        if (kind == 2) {
            if (name.isEmpty())
                name = QFileDialog::getOpenFileName(this, "Abrir", "", "Pixel Studio (*.ps3d)");
            if (name.isEmpty())
                return false;
            QFile file(name);
            if (!file.open(QIODevice::ReadOnly) ||
                !next.read(doc = QJsonDocument::fromJson(file.readAll()).object())) {
                QMessageBox::warning(this, "Error", "Proyecto inválido");
                return false;
            }
        }
        if (!discard())
            return false;
        stop();
        s = next;
        bone = 0;
        poseBuffer = {};
        weightBuffer.clear();
        rigSearch->clear();
        clipboard.clear();
        path = name;
        auto cfg = doc.value("brush").toObject();
        if (!cfg.empty()) {
            brush = QColor(cfg["color"].toString());
            secondary = QColor(cfg["secondary"].toString());
            radius = qBound(1, cfg["size"].toInt(), 65);
            opacity = qBound(1, cfg["opacity"].toInt(), 100);
            effect = qBound(0, cfg["effect"].toInt(), int(brushes().size() - 1));
            strength = cfg["strength"].toInt(100);
            hardness = cfg["hardness"].toInt(100);
            square = cfg["square"].toBool();
        }
        if (!name.isEmpty())
            remember();
        selection.clear();
        tracks->chosen.clear();
        tracks->buffer.clear();
        search->clear();
        dirty = false;
        resetHistory();
        selected = 0;
        frame = 0;
        tabs->setCurrentIndex(0);
        sync();
        return true;
    }
    void exportFrames(bool loose = true) {
        QString folder = QFileDialog::getExistingDirectory(this, "Destino del atlas");
        if (folder.isEmpty())
            return;
        folder += "/" + s.clip + "-" + QDateTime::currentDateTime().toString("yyyyMMdd-hhmmsszzz");
        auto watcher = new QFutureWatcher<QString>(this);
        connect(watcher, &QFutureWatcher<QString>::finished, this, [=, this] {
            auto error = watcher->result();
            watcher->deleteLater();
            if (error.isEmpty())
                statusBar()->showMessage("Exportado en " + folder);
            else
                QMessageBox::warning(this, "Error", error);
        });
        statusBar()->showMessage("Exportando…");
        watcher->setFuture(
            QtConcurrent::run([scene = s, folder, loose] { return scene.exportSheet(folder, loose); }));
    }
};
void Studio::sync() {
    for (int i : selection.values())
        if (i >= s.parts.size() || i < 0)
            selection.remove(i);
    selected = qBound(0, selected, qMax(0, int(s.parts.size()) - 1));
    ink = qBound(0, ink, int(s.palette.size() - 1));
    if (!selection.contains(selected)) {
        selection.clear();
        if (valid())
            selection.insert(selected);
    }
    {
        QSignalBlocker guard(library);
        library->clear();
        library->addItems(s.names());
        library->setCurrentText(s.clip);
    }
    timer.setInterval(qRound(1000. / s.fps));
    tracks->sizeToFit();
    sceneTree();
    if (rigging())
        rigTreeSync();
    tick(frame);
    requestPanel();
    setWindowTitle((path.isEmpty() ? QString("Sin título") : QFileInfo(path).baseName()) +
                   "[*]  —  Pixel Studio");
}
void Studio::sceneTree() {
    QSignalBlocker guard(tree);
    int pos = tree->verticalScrollBar()->value();
    QSet<int> collapsed;
    for (int i = 0; i < items.size(); i++)
        if (!items[i]->isExpanded() && items[i]->childCount())
            collapsed.insert(i);
    tree->clear();
    items.clear();
    auto query = search->text().trimmed();
    for (int i = 0; i < s.parts.size(); i++) {
        auto &p = s.parts[i];
        auto item = new QTreeWidgetItem;
        item->setData(0, Qt::UserRole, i);
        item->setText(0, p.name);
        item->setIcon(0, glyph(p.group ? 16 : 15));
        if (!p.locked)
            item->setFlags(item->flags() | Qt::ItemIsEditable);
        if (p.parent < 0)
            tree->addTopLevelItem(item);
        else
            items[p.parent]->addChild(item);
        items << item;
        item->setExpanded(!collapsed.contains(i));
        item->setHidden(!query.isEmpty());
        if (!query.isEmpty() && p.name.contains(query, Qt::CaseInsensitive))
            for (auto a = item; a; a = a->parent()) {
                a->setHidden(false);
                a->setExpanded(true);
            }
        item->setSelected(selection.contains(i));
        item->setIcon(1, p.visible ? glyph(13) : QIcon());
        item->setText(1, p.visible ? "" : "–");
        item->setIcon(2, p.locked ? glyph(14) : QIcon());
        item->setText(2, p.locked ? "" : "·");
        item->setToolTip(1, "Mostrar u ocultar");
        item->setToolTip(2, "Bloquear o desbloquear");
    }
    tree->verticalScrollBar()->setValue(pos);
}
void Studio::erase() {
    if (tracks->hasFocus() && !tracks->chosen.empty()) {
        tracks->drop();
        return;
    }
    if (rigging()) {
        rigDelete();
        return;
    }
    if (!editable())
        return;
    record();
    for (int i = int(s.parts.size()) - 1; i >= 0; i--)
        if (selection.contains(i) && !s.parts[i].locked) {
            int par = s.parts[i].parent;
            s.parts.removeAt(i);
            for (auto &p : s.parts) {
                if (p.parent == i)
                    p.parent = par;
                else if (p.parent > i)
                    p.parent--;
            }
        }
    selection.clear();
    tracks->chosen.clear();
    tracks->buffer.clear();
    sync();
}
void Studio::group(bool split) {
    if (!editable())
        return;
    if (split) {
        if (!part().group)
            return;
        QSet<int> children;
        for (int i = 0; i < s.parts.size(); i++)
            if (s.parts[i].parent == selected)
                children.insert(i);
        if (!children.empty()) {
            record();
            if (!reparent(children, part().parent))
                return;
        }
        selection = {selected};
        erase();
        return;
    }
    for (int i : selection)
        if (s.parts[i].locked)
            return;
    record();
    Part p;
    p.group = true;
    p.name = "Grupo";
    s.parts << p;
    int id = s.parts.size() - 1;
    selected = id;
    reparent(selection, id);
    sync();
}
void Studio::importModel() {
    auto file = QFileDialog::getOpenFileName(this, "Importar geometría", "",
                                             "3D (*.obj *.glb *.gltf *.fbx *.dae *.stl *.ply)");
    if (file.isEmpty())
        return;
    Scene next = s;
    if (!next.loadModel(file)) {
        QMessageBox::warning(this, "Error", "No se encontraron triángulos válidos");
        return;
    }
    record();
    selected = s.parts.size();
    s = next;
    selection.clear();
    tabs->setCurrentIndex(0);
    sync();
}
void Studio::layoutViews() {
    int m = layoutMode->currentIndex();
    views->setOrientation(m == 3 ? Qt::Vertical : Qt::Horizontal);
    model->pixelated = m == 5;
    uv->setVisible(m == 6 || m == 7);
    model->setVisible(m != 1 && m != 4 && m != 6);
    model->compare = pixel->compare = automatic->compare = (m == 8);
    automatic->setVisible(m == 8);
    pixel->setVisible(m == 1 || m == 2 || m == 3 || m == 8);
    compass->setVisible(m == 4);
    views->setSizes({400, 400, 400, 400, 400});
    updateViews();
}
void Studio::setTool(int i) {
    if (rigging() && i == IK && rigMode != 2) {
        rigModeChanged(2);
    }
    if (i < 0 || i > Restore)
        return;
    if (i >= Pen && workspace != 3)
        tabs->setCurrentIndex(3);
    if (((i >= Vertex && i <= Face) || (i == IK && !rigging())) && !advanced) {
        advanced = true;
        advancedMode->setChecked(true);
        workspaceChanged(workspace);
    }
    if (i >= Vertex && i <= Face && workspace != 0)
        tabs->setCurrentIndex(0);
    if (i >= Joint && i <= IK && workspace != 2 && workspace != 5)
        tabs->setCurrentIndex(2);
    if (i >= Move && i <= IK && workspace > 2 && workspace != 5)
        tabs->setCurrentIndex(0);
    if (i >= Pen && surface && model->isHidden() && uv->isHidden())
        layoutMode->setCurrentIndex(2);
    else if (i >= Pen && !surface && pixel->isHidden())
        layoutMode->setCurrentIndex(1);
    if (i >= Move && i <= IK && model->isHidden())
        layoutMode->setCurrentIndex(0);
    if (i == Joint || i == IK) {
        bones = true;
        requestPanel();
    }
    if (workspace == 3 && i != tool)
        requestPanel();
    tool = Tool(i);
    if (rigging())
        requestPanel();
    tools->button(i)->setChecked(true);
    hint(workspace == 3 && surface && i >= Pen ? "Clic y arrastre para pintar   ·   Botón derecho para "
                                                 "girar   ·   Mayús + clic toma el color"
                                               : tools->button(i)->toolTip());
    if (rigging())
        rigHint();
    updateViews();
}
void Studio::workspaceChanged(int w) {
    if (w == 5 && tutorialStep >= 0)
        guideStep(5);
    if (w != workspace) {
        if (rigging())
            model->abort();
        tracks->chosen.clear();
        tracks->buffer.clear();
        if (w == 5) {
            stop();
            rigMode = 0;
            scope = 0;
            endpoint = 0;
            bone = qBound(0, bone, qMax(0, int(s.rig.bones.size()) - 1));
        }
    }
    workspace = w;
    explorers->setCurrentIndex(w == 5);
    left->setWindowTitle(w == 5 ? "Esqueleto" : "Escena");
    modes->setVisible(w == 5);
    poses->setVisible(w == 5 && rigMode == 2);
    poseApply->setVisible(w == 5 && rigMode == 2);
    if (w == 5 && s.rig.bones.empty() && s.parts.size() > 3 && s.parts.at(0).name == "Cuerpo" &&
        s.parts.at(3).name == "Cola" && !s.rigBackup.size()) {
        record("Preparar rig del castor");
        s.generateRig(0);
    }
    paintBar->setVisible(w == 3);
    if (layoutMode->count() > 5)
        while (layoutMode->count() > 5)
            layoutMode->removeItem(5);
    if (w == 3)
        layoutMode->addItems({"Pintura pixelada", "Textura 2D", "3D y textura", "Comparar estilos"});
    layoutMode->setItemText(0, w == 3 ? "Pintura 3D" : "Solo 3D");
    layoutMode->setItemText(1, w == 3 ? "Sprite" : "Solo píxeles");
    for (auto name : commands.keys()) {
        auto a = commands[name];
        if (!a->property("normalKey").isValid())
            a->setProperty("normalKey", a->shortcut().toString());
        auto key = a->property("normalKey").toString();
        if (QStringList{"P", "B", "G", "I", "F", "E", "X"}.contains(key))
            a->setShortcut(QKeySequence(w == 3 ? "" : key));
    }
    for (auto act : paintBar->findChildren<QAction *>())
        if (act->property("paintShortcut").toBool())
            act->setEnabled(w == 3);
    bones = w == 5;
    focusMode = false;
    maximize->setChecked(false);
    left->setVisible(w != 4);
    right->show();
    bottom->setVisible(w == 2 || w == 3);
    bar->setVisible(w != 4);
    recording->setVisible(w == 2);
    trackArea->setVisible(w == 2 || w == 3);
    for (auto b : tools->buttons()) {
        int i = tools->id(b);
        toolActions[i]->setVisible(
            i == Pick || (i >= Move && i <= Scale && (w <= 2 || w == 5)) ||
            (i >= Vertex && i <= Face && advanced && w == 0) ||
            (i >= Joint && i <= IK && (w == 5 || (w == 2 && (advanced || i == Joint)))) ||
            (i >= Pen && w == 3));
    }
    toolActions[12]->setVisible(w == 0);
    if (w == 5) {
        rigModeChanged(rigMode);
        return;
    }
    if (w == 2)
        resizeDocks({bottom}, {205}, Qt::Vertical);
    properties->verticalScrollBar()->setValue(0);
    layoutMode->setCurrentIndex(w == 4 ? 4 : w == 3 ? 2 : w == 1 ? 2 : 0);
    layoutViews();
    setTool(w == 3 ? Pen : w == 5 ? Joint : w == 2 ? Move : Pick);
    sync();
}
Studio::Studio() {
    resize(1220, 790);
    setDockOptions(AnimatedDocks | AllowTabbedDocks);
    setStyleSheet(R"(
 QWidget{color:#ededed;background:#252525;font-size:13px;selection-background-color:#514638;selection-color:white;}
 QMainWindow::separator,QSplitter::handle{background:#121314;width:2px;height:2px;}
 QDockWidget::title{padding:9px;background:#262729;color:#b7b7ba;}
 QPushButton,QToolButton,QComboBox,QLineEdit,QSpinBox,QDoubleSpinBox{background:#363739;border:1px solid #414245;border-radius:3px;padding:4px;}
 QPushButton:hover,QToolButton:hover{background:#46474a;}
 QPushButton:checked,QToolButton:checked{background:#454545;border-color:#666666;}
 QPushButton:disabled{color:#888;}
 QPushButton#primary{background:#c9a16c;color:#1e1e1e;border:0;font-weight:600;padding:8px;}
 QPushButton#primary:hover{background:#ffd596;}
 QToolBar{border:0;padding:4px;spacing:5px;}
 QToolBar QToolButton{background:transparent;border:none;}
 QToolBar QToolButton:hover{background:#404144;}
 QScrollBar:vertical{background:#252525;width:8px;margin:0;}
 QScrollBar::handle:vertical{background:#56575a;min-height:22px;border-radius:4px;}
 QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;}
 QToolBar QToolButton:checked{background:#494949;}
 QTabBar::tab{padding:9px 10px;color:#babbbd;border-bottom:2px solid transparent;}
 QTabBar::tab:selected{border-bottom:2px solid #eabe7a;color:#ffe0ad;background:#2d2d2e;}
 QTreeWidget,QListWidget,QScrollArea{border:0;outline:0;}
 QTreeWidget::item{height:24px;}
 QTreeWidget::item:selected,QListWidget::item:selected{background:#46413b;color:white;}
 QGroupBox{font-weight:600;border:0;border-top:1px solid #38393a;margin-top:10px;padding-top:14px;}
 QGroupBox::title{subcontrol-origin:margin;left:2px;}
 QSlider::groove:horizontal{background:#464749;height:4px;}
 QSlider::sub-page:horizontal{background:#cba76f;}
 QSlider::handle:horizontal{background:#eee;width:12px;margin:-4px 0;border-radius:6px;}
 QToolTip{background:#353537;border:1px solid #515151;padding:5px;color:white;}
 QStatusBar{color:#bbb;}
 )");
    auto header = addToolBar("Espacios");
    header->setMovable(false);
    header->setIconSize({19, 19});
    auto menu = menuBar()->addMenu("Archivo");
    auto editMenu = menuBar()->addMenu("Editar");
    auto viewMenu = menuBar()->addMenu("Ver");
    auto objectMenu = menuBar()->addMenu("Objeto");
    auto modeling = menuBar()->addMenu("Modelado");
    auto animation = menuBar()->addMenu("Animación");
    auto artMenu = menuBar()->addMenu("Pixel Art");
    auto renderMenu = menuBar()->addMenu("Renderizado");
    auto windows = menuBar()->addMenu("Ventana");
    auto help = menuBar()->addMenu("Ayuda");
    menu->addAction("Inicio", this, &Studio::showStart);
    auto command = [&](QString text, QString shortcut, Fn fn, bool show = false) {
        auto a = new QAction(text, this);
        a->setShortcut(QKeySequence(shortcut));
        addAction(a);
        commands[text] = a;
        if (shortcut.size() == 1 || shortcut == "Delete" || shortcut == "Space" || shortcut == "Tab") {
            connect(qApp, &QApplication::focusChanged, a,
                    [this, a] { a->setEnabled(!selectingText()); });
        }
        connect(a, &QAction::triggered, this, [fn] { fn(); });
        if (show)
            menu->addAction(a);
    };
    command("Nuevo", "Ctrl+N", [this] { load(0); }, true);
    command("Abrir", "Ctrl+O", [this] { load(2); }, true);
    command("Guardar", "Ctrl+S", [this] { save(false); }, true);
    command("Guardar como…", "Ctrl+Shift+S", [this] { save(true); }, true);
    command("Importar modelo", "Ctrl+I", [this] { importModel(); }, true);
    command(
        "Exportar hoja", "Ctrl+E",
        [this] {
            tabs->setCurrentIndex(4);
            preview();
        },
        true);
    command("Deshacer", "Ctrl+Z", [this] { history(true); }, true);
    command("Rehacer", "Ctrl+Shift+Z", [this] { history(false); }, true);
    auto undoAction = commands["Deshacer"], redoAction = commands["Rehacer"];
    undoAction->setShortcuts(QKeySequence::Undo);
    auto redoKeys = QKeySequence::keyBindings(QKeySequence::Redo);
    for (auto key : {QKeySequence("Ctrl+Shift+Z"), QKeySequence("Ctrl+Y")})
        if (!redoKeys.contains(key))
            redoKeys << key;
    redoAction->setShortcuts(redoKeys);
    undoAction->setEnabled(false);
    redoAction->setEnabled(false);
    connect(&stack, &QUndoStack::canUndoChanged, undoAction, &QAction::setEnabled);
    connect(&stack, &QUndoStack::canRedoChanged, redoAction, &QAction::setEnabled);
    connect(&stack, &QUndoStack::cleanChanged, this, [this](bool clean) {
        dirty = !clean;
        setWindowModified(!clean);
    });
    auto iconAction = [&](QString name, int id) {
        auto a = commands[name];
        a->setIcon(glyph(id));
        a->setToolTip(name + "  " + a->shortcut().toString(QKeySequence::NativeText));
        header->addAction(a);
    };
    iconAction("Nuevo", 19);
    iconAction("Abrir", 16);
    iconAction("Guardar", 20);
    iconAction("Importar modelo", 21);
    header->addSeparator();
    iconAction("Deshacer", 17);
    iconAction("Rehacer", 18);
    for (auto a : {undoAction, redoAction}) {
        menu->removeAction(a);
        editMenu->addAction(a);
    }

    auto log = new QDockWidget("Historial", this);
    log->setWidget(new QUndoView(&stack, log));
    addDockWidget(Qt::RightDockWidgetArea, log);
    log->hide();
    windows->addAction(log->toggleViewAction());
    command("Cancelar gesto", "Esc", [this] {
        if (uv->down) {
            uv->down = false;
            cancel();
        }
        model->abort();
        pixel->abort();
    });
    command("Reproducir o pausar", "Space", [this] { toggle(); });
    command("Fijar clave", "I", [this] { insert(false); });
    command("Guardar pose", "K", [this] { insert(false); });
    command("Centrar selección", "F", [this] { focusPart(); });
    command("Eliminar", "Delete", [this] { erase(); });
    command("Cambiar modo", "Tab", [this] { setTool(tool == Vertex ? Pick : Vertex); });
    command("Buscar comandos", "Ctrl+K", [this] { runCommand(); });
    command("Guía rápida", "", [this] { guideStep(0); }, true);
    auto space = [&] {
        auto x = new QWidget;
        x->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        header->addWidget(x);
    };
    space();
    for (auto w :
         QStringList{"Modelado", "Materiales", "Animación", "Pixel Art", "Exportación", "Rigging"})
        tabs->addTab(w);
    tabs->setExpanding(false);
    header->addWidget(tabs);
    space();
    header->addWidget(advancedMode);
    header->addAction("Buscar", [this] { runCommand(); });
    iconAction("Exportar hoja", 22);
    editMenu->addAction(commands["Buscar comandos"]);
    objectMenu->addAction("Agrupar", [this] { group(false); });
    objectMenu->addAction(commands["Eliminar"]);
    animation->addAction("Crear animación…", this, &Studio::createClip);
    animation->addAction(commands["Fijar clave"]);
    animation->addAction(commands["Reproducir o pausar"]);
    artMenu->addAction("Editar sprites", [this] { tabs->setCurrentIndex(3); });
    renderMenu->addAction(commands["Exportar hoja"]);
    help->addAction(commands["Guía rápida"]);
    header->addAction(log->toggleViewAction());
    auto viewer = [this] {
        QDialog d(this);
        d.resize(840, 590);
        d.setWindowTitle("Reproductor de sprites");
        auto box = new QVBoxLayout(&d);
        auto c = new Compass(*this);
        box->addWidget(c);
        auto controls = row(box);
        auto dirs = new QComboBox;
        dirs->addItems({"1 vista", "4 vistas", "8 vistas", "16 vistas"});
        dirs->setCurrentIndex(2);
        controls->addWidget(dirs);
        connect(dirs, &QComboBox::activated, c, [c](int i) {
            c->count = QList<int>{1, 4, 8, 16}[i];
            c->solo = -1;
            c->update();
        });
        auto bg = new QComboBox;
        bg->addItems({"Neutro", "Césped", "Tierra", "Agua"});
        controls->addWidget(bg);
        connect(bg, &QComboBox::activated, c, [c](int i) {
            c->texture = {};
            c->field = QColor(QStringList{"#262626", "#507141", "#826246", "#386d80"}[i]);
            c->update();
        });
        button(controls, "Textura…", [&] {
            auto path = QFileDialog::getOpenFileName(&d, "Fondo", "", "Imagen (*.png *.jpg *.webp)");
            if (!path.isEmpty()) {
                c->texture = QImage(path);
                c->update();
            }
        });
        auto playing = timer.isActive();
        if (!playing)
            toggle();
        connect(&timer, &QTimer::timeout, c, [c] { c->update(); });
        button(controls, "Pausa / Reproducir", [this] { toggle(); });
        d.exec();
        if (timer.isActive() != playing)
            toggle();
    };
    artMenu->addAction("Reproductor de sprites", viewer);
    animation->addAction("Reproductor de sprites", viewer);
    auto dock = [&](QString name, Qt::DockWidgetArea area, QWidget *widget) {
        auto d = new QDockWidget(name, this);
        d->setWidget(widget);
        addDockWidget(area, d);
        windows->addAction(d->toggleViewAction());
        return d;
    };
    auto explorer = new QWidget;
    auto l = new QVBoxLayout(explorer);
    search->setPlaceholderText("Buscar pieza");
    search->setClearButtonEnabled(true);
    l->addWidget(search);
    tree->setHeaderHidden(true);
    tree->setColumnCount(3);
    tree->setIndentation(13);
    tree->setIconSize({16, 16});
    auto h = tree->header();
    h->setStretchLastSection(false);
    h->setSectionResizeMode(0, QHeaderView::Stretch);
    h->setMinimumSectionSize(20);
    tree->setColumnWidth(1, 24);
    tree->setColumnWidth(2, 24);
    tree->setDragDropMode(QAbstractItemView::InternalMove);
    tree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tree->setContextMenuPolicy(Qt::CustomContextMenu);
    l->addWidget(tree, 1);
    explorers->addWidget(explorer);
    left = dock("Escena", Qt::LeftDockWidgetArea, explorers);
    explorer->setMinimumWidth(192);
    auto shapes = modeling->addMenu("Añadir");
    for (QString name : QStringList{"Cubo", "Esfera", "Cilindro", "Cápsula", "Cono", "Plano", "Toroide"})
        shapes->addAction(name, [this, name] { shape(name); });
    shapes->addAction("Importar 3D…", [this] { importModel(); });
    auto add = new QPushButton(glyph(12), "Añadir");
    add->setMenu(shapes);
    auto foot = row(l);
    foot->addWidget(add);
    auto groupBtn = button(foot, "", [this] { group(false); }, "Agrupar");
    groupBtn->setIcon(glyph(16));
    button(foot, "", [this] { erase(); }, "Eliminar")->setIcon(glyph(23));
    connect(search, &QLineEdit::textChanged, this, [this] { sceneTree(); });
    connect(tree, &QTreeWidget::itemSelectionChanged, this, [this] {
        selection.clear();
        for (auto item : tree->selectedItems())
            selection.insert(items.indexOf(item));
        if (selection.empty())
            return;
        selected = items.indexOf(tree->currentItem());
        if (!selection.contains(selected))
            selected = *selection.begin();
        requestPanel();
        updateViews();
        tracks->update();
    });
    connect(tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *a, int col) {
        int i = items.indexOf(a);
        if (i < 0 || !col)
            return;
        record();
        auto &p = s.parts[i];
        if (col == 1)
            p.visible = !p.visible;
        else
            p.locked = !p.locked;
        QTimer::singleShot(0, this, &Studio::sync);
    });
    connect(tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *a, int col) {
        if (!col)
            tree->editItem(a, 0);
    });
    connect(tree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem *a, int) {
        int i = items.indexOf(a);
        if (i < 0)
            return;
        record();
        s.parts[i].name = a->text(0);
        requestPanel();
        updateViews();
        tracks->update();
    });
    tree->relocate = [this](int parent) {
        record();
        if (!reparent(selection, parent))
            hint("El grupo no puede depender de sí mismo ni mover piezas bloqueadas.");
        sync();
    };
    connect(tree, &QTreeWidget::customContextMenuRequested, this, [this](QPoint pt) {
        if (!valid())
            return;
        QMenu m;
        m.addAction("Renombrar", [this] { tree->editItem(items[selected]); });
        m.addAction("Duplicar", [this] {
            record();
            auto p = part();
            p.uid = QUuid::createUuid();
            p.name += " copia";
            p.pos[0] += .2;
            s.parts << p;
            selected = s.parts.size() - 1;
            sync();
        });
        m.addAction("Agrupar", [this] { group(false); });
        if (part().group)
            m.addAction("Desagrupar", [this] { group(true); });
        m.addAction("Sacar del grupo", [this] { tree->relocate(-1); });
        m.addAction("Eliminar", [this] { erase(); });
        m.exec(tree->viewport()->mapToGlobal(pt));
    });
    properties->setWidgetResizable(true);
    properties->setMinimumWidth(258);
    properties->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    right = dock("Propiedades", Qt::RightDockWidgetArea, properties);
    auto central = new QWidget;
    setCentralWidget(central);
    auto box = new QVBoxLayout(central);
    box->setContentsMargins(0, 0, 0, 0);
    auto top = row(box);
    top->setContentsMargins(8, 3, 8, 1);
    layoutMode->addItems({"Solo 3D", "Solo píxeles", "Lado a lado", "Arriba y abajo", "Ocho vistas"});
    layoutMode->setMinimumContentsLength(16);
    layoutMode->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    top->addWidget(layoutMode);
    connect(layoutMode, &QComboBox::currentIndexChanged, this, [this] { layoutViews(); });
    auto opts = new QToolButton;
    opts->setText("Vista");
    opts->setMenu(viewMenu);
    opts->setPopupMode(QToolButton::InstantPopup);
    top->addWidget(opts);
    auto flag = [&](QString title, bool &field) {
        auto a = viewMenu->addAction(title);
        a->setCheckable(true);
        a->setChecked(field);
        connect(a, &QAction::toggled, this, [this, &field](bool on) {
            field = on;
            updateViews();
        });
    };
    flag("Cuadrícula", model->grid);
    flag("Alámbrico", model->wire);
    flag("Normales", model->normals);
    flag("Color uniforme", model->solid);
    flag("Ajustar a pasos de 0,1 y 15°", model->snap);
    flag("Rotación local", model->local);
    viewMenu->addAction("Fondo…", [this] {
        auto c = QColorDialog::getColor(model->bg, this);
        if (c.isValid()) {
            model->bg = c;
            updateViews();
        }
    });
    for (int i = 0; i < 4; i++)
        viewMenu->addAction(QStringList{"Frontal", "Lateral", "Superior", "Isométrica"}[i], [this, i] {
            record("Cámara");
            s.angle = i == 3 ? 45 : i == 1 ? 90 : 0;
            s.pitch = i == 3 ? 35.264 : i == 2 ? 90 : 0;
            sync();
        });
    viewMenu->addAction(commands["Centrar selección"]);
    top->addStretch();
    button(top, "Reencuadrar", [this] {
        record();
        s.target = {};
        s.zoom = 1;
        s.pitch = 30;
        s.angle = 0;
        sync();
    });
    maximize = button(top, "Ampliar", [this] {
        focusMode = !focusMode;
        left->setVisible(!focusMode && workspace != 4);
        right->setVisible(!focusMode);
        bottom->setVisible(!focusMode &&
                           (workspace == 2 || workspace == 3 || (rigging() && rigMode == 2)));
    });
    maximize->setCheckable(true);
    auto viewRow = row(box);
    box->setStretchFactor(viewRow, 1);
    viewRow->setSpacing(0);
    bar->setOrientation(Qt::Vertical);
    bar->setIconSize({21, 21});
    viewRow->addWidget(bar);
    QStringList names = {"Seleccionar",        "Mover",   "Rotar",    "Escalar",
                         "Vértices",           "Aristas", "Caras",    "Articulaciones",
                         "Cinemática inversa", "Pincel",  "Borrador", "Restaurar"};
    QStringList keys = {"V", "G", "R", "S", "1", "2", "3", "J", "Y", "P", "E", "B"};
    QStringList tips = {"Haz clic sobre una pieza",
                        "Arrastra el centro o una flecha",
                        "Arrastra uno de los anillos",
                        "Arrastra el centro o un extremo",
                        "Arrastra el vértice más cercano",
                        "Desplaza dos vértices",
                        "Desplaza un triángulo",
                        "Arrastra una articulación",
                        "Arrastra el extremo de una cadena de dos eslabones",
                        "Pinta sobre la superficie o retoca un cuadro",
                        "Deja un píxel transparente",
                        "Recupera el render original"};
    for (int i = 0; i < names.size(); i++) {
        auto b = new QToolButton;
        b->setIcon(glyph(i));
        b->setFixedSize(34, 33);
        b->setCheckable(true);
        b->setAccessibleName(names[i]);
        b->setToolTip(names[i] + "  (" + keys[i] + ")   ·   " + tips[i]);
        toolActions[i] = bar->addWidget(b);
        tools->addButton(b, i);
        command(names[i], keys[i], [this, i] {
            setTool(i);
            layoutViews();
        });
        if (i == Scale) {
            auto plus = new QToolButton;
            plus->setIcon(glyph(12));
            plus->setToolTip("Añadir un objeto o importar un modelo");
            plus->setMenu(shapes);
            plus->setPopupMode(QToolButton::InstantPopup);
            toolActions[12] = bar->addWidget(plus);
        }
    }
    connect(tools, &QButtonGroup::idClicked, this, [this](int i) {
        setTool(i);
        layoutViews();
    });
    auto brushRow = new QWidget;
    auto brushes = new QHBoxLayout(brushRow);
    brushes->setContentsMargins(4, 0, 4, 0);
    preset->addItems(this->brushes());
    brushes->addWidget(preset);
    surfaceTools = {preset, brushSize, brushOpacity};
    connect(preset, &QComboBox::activated, this, [this](int i) {
        effect = i;
        surface = true;
        setTool(Pen);
        requestPanel();
    });
    for (auto b : {primaryInk, secondaryInk}) {
        b->setFixedSize(27, 24);
        brushes->addWidget(b);
        b->setToolTip(b == primaryInk ? "Color principal" : "Color secundario");
        connect(b, &QPushButton::clicked, this, [this, b] {
            auto &c = b == primaryInk ? brush : secondary;
            auto chosen = QColorDialog::getColor(c, this);
            if (chosen.isValid())
                c = chosen;
            updateInk();
        });
    }
    button(
        brushes, "Intercambiar",
        [this] {
            std::swap(brush, secondary);
            updateInk();
        },
        "Intercambiar colores");
    for (auto spin : {brushSize, brushOpacity}) {
        spin->setRange(1, spin == brushSize ? 65 : 100);
        spin->setPrefix(spin == brushSize ? "Radio " : "Op. ");
        spin->setSuffix(spin == brushSize ? " px" : " %");
        brushes->addWidget(spin);
        connect(spin, &QSpinBox::valueChanged, this, [this, spin](int x) {
            (spin == brushSize ? radius : opacity) = x;
            model->update();
        });
    }
    for (int i = 0; i < 3; i++) {
        auto btn = new QPushButton(QString("XYZ").mid(i, 1));
        btn->setCheckable(true);
        btn->setFixedWidth(25);
        btn->setToolTip("Simetría " + btn->text());
        brushes->addWidget(btn);
        surfaceTools << btn;
        connect(btn, &QPushButton::clicked, this, [this, i](bool on) {
            if (on)
                symmetry |= 1 << i;
            else
                symmetry &= ~(1 << i);
        });
    }
    brushes->addWidget(tip2d);
    brushes->addStretch();
    paintBar->addWidget(brushRow);
    box->insertWidget(1, paintBar);
    auto shortcut = [this](QString key, Fn fn) {
        auto a = new QAction(paintBar);
        a->setShortcut(QKeySequence(key));
        a->setProperty("paintShortcut", true);
        addAction(a);
        connect(a, &QAction::triggered, this, [this, fn] {
            if (workspace == 3 && !selectingText()) {
                fn();
                updateInk();
            }
        });
    };
    for (auto pair : QMap<QString, int>{{"B", 0}, {"P", 1}, {"G", 2}, {"I", 4}}.asKeyValueRange())
        shortcut(pair.first, [this, i = pair.second] {
            if (!surface && i < 2) {
                setTool(Pen);
                return;
            }
            surface = true;
            requestPanel();
            effect = i;
            setTool(Pen);
        });
    shortcut("E", [this] { setTool(Erase); });
    shortcut("X", [this] { std::swap(brush, secondary); });
    shortcut("[", [this] { radius = qMax(1, radius - 1); });
    shortcut("]", [this] { radius = qMin(65, radius + 1); });
    shortcut("F", [this] {
        brushSize->setFocus();
        brushSize->selectAll();
    });
    folded.insert("Filtro Pixel Art");
    folded.insert("Iluminación");
    folded.insert("Color y contorno");
    folded.insert("Estilos");
    folded.insert("Pose exacta");
    folded.insert("Posición exacta");
    folded.insert("Límites de movimiento");
    for (auto name : {"Forma y sombras", "Acabado artesanal", "Estilos anteriores"})
        folded.insert(name);
    views->addWidget(model);
    automatic->automatic = true;
    automatic->setAttribute(Qt::WA_TransparentForMouseEvents);
    views->addWidget(automatic);
    views->addWidget(pixel);
    views->addWidget(compass);
    views->addWidget(uv);
    views->setChildrenCollapsible(false);
    viewRow->addWidget(views, 1);
    auto transport = row(box);
    transport->setAlignment(Qt::AlignVCenter);
    transport->setContentsMargins(8, 2, 8, 8);
    transport->addWidget(library);
    connect(library, &QComboBox::activated, this, [this] { switchClip(library->currentText()); });
    button(
        transport, "‹",
        [this] {
            stop();
            tick((frame + s.frames - 1) % s.frames);
        },
        "Cuadro anterior");
    play = button(transport, "▶   Reproducir", [this] { toggle(); }, "Reproducir o pausar con Espacio");
    button(
        transport, "›",
        [this] {
            stop();
            tick((frame + 1) % s.frames);
        },
        "Cuadro siguiente");
    transport->addWidget(count);
    transport->addStretch();
    recording->setChecked(true);
    transport->addWidget(recording);
    connect(recording, &QCheckBox::clicked, this, [this](bool on) { autoKey = on; });
    auto time = new QWidget;
    auto t = new QVBoxLayout(time);
    t->setContentsMargins(4, 1, 4, 4);
    auto controls = row(t);
    button(controls, "＋ Animación", [this] { createClip(); });
    button(controls, "◆ Fijar clave", [this] { insert(false); });
    button(controls, "Quitar clave", [this] { insert(true); });
    button(controls, "Marcador", [this] {
        record();
        auto m = s.markers[s.clip].toObject();
        auto k = QString::number(frame);
        if (m.contains(k))
            m.remove(k);
        else
            m[k] = true;
        s.markers[s.clip] = m;
        tracks->update();
    });
    controls->addStretch();
    button(controls, "−", [this] {
        tracks->step = qMax(22, tracks->step - 8);
        tracks->sizeToFit();
    });
    button(controls, "+", [this] {
        tracks->step = qMin(120, tracks->step + 8);
        tracks->sizeToFit();
    });
    time->setMinimumHeight(178);
    t->addWidget(trackArea);
    trackArea->setWidget(tracks);
    trackArea->setMinimumHeight(80);
    bottom = dock("Línea de tiempo", Qt::BottomDockWidgetArea, time);
    setupRig(top, controls);
    tip->setStyleSheet("padding:5px;color:#cbcacc;");
    statusBar()->addWidget(tip, 1);
    hint = [this](QString msg) {
        if (tutorialStep < 0 || rigging())
            tip->setText(msg);
    };
    stop = [this] {
        if (playing) {
            playing = false;
            model->update();
        }
        timer.stop();
        play->setText("▶   Reproducir");
    };
    updateViews = [this] {
        model->update();
        automatic->update();
        pixel->update();
        compass->update();
        uv->update();
    };
    refresh = [this] { sync(); };
    paintedView = [this] {
        // Strokes never change scene structure or timing. Rebuild controls
        // only when painting created a new layer.
        if (valid() && stack.index() > 0) {
            auto edit = dynamic_cast<const Edit *>(stack.command(stack.index() - 1));
            if (edit && selected < edit->before.scene.parts.size() &&
                edit->before.scene.parts.at(selected).texture.layers.size() !=
                    part().texture.layers.size())
                requestPanel();
        }
        updateViews();
    };
    select = [this](int i) {
        if (i < 0 || i >= items.size())
            return;
        selected = i;
        selection = {i};
        QSignalBlocker guard(tree);
        tree->clearSelection();
        tree->setCurrentItem(items[i]);
        tree->scrollToItem(items[i]);
        tracks->update();
        trackArea->ensureVisible(0, (i + 1) * 25 + 12, 0, 12);
        requestPanel();
        updateViews();
    };
    tracks->seek = [this](int f) {
        tick(f);
        requestPanel();
    };
    connect(&timer, &QTimer::timeout, this, [this] { tick((frame + 1) % s.frames); });
    connect(tabs, &QTabBar::currentChanged, this, &Studio::workspaceChanged);
    connect(advancedMode, &QCheckBox::clicked, this, [this](bool on) {
        advanced = on;
        prefs.setValue("advanced", on);
        workspaceChanged(workspace);
    });
    advanced = prefs.value("advanced", false).toBool();
    advancedMode->setChecked(advanced);
    s.beaver();
    workspaceChanged(0);
    resizeDocks({left, right}, {220, 274}, Qt::Horizontal);
}

static QVBoxLayout *section(QVBoxLayout *panel, QString name, QSet<QString> &folded) {
    auto head = new QPushButton;
    head->setStyleSheet(
        "text-align:left;border:0;border-radius:0;background:#2c2d2f;padding:7px;font-weight:600;");
    auto content = new QWidget;
    auto body = new QVBoxLayout(content);
    body->setContentsMargins(2, 3, 2, 5);
    body->setSpacing(7);
    panel->addWidget(head);
    panel->addWidget(content);
    auto show = [=, &folded] {
        bool open = !folded.contains(name);
        content->setVisible(open);
        head->setText((open ? "⌄   " : "›   ") + name);
    };
    show();
    QObject::connect(head, &QPushButton::clicked, head, [=, &folded] {
        if (folded.contains(name))
            folded.remove(name);
        else
            folded.insert(name);
        show();
    });
    return body;
}
#include "layers.inc"
#include "rigui.inc"
void Studio::inspect() {
    updateInk();
    int scroll = properties->verticalScrollBar()->value();
    auto old = properties->takeWidget();
    if (old) {
        old->hide();
        old->deleteLater();
    }
    auto widget = new QWidget;
    auto panel = new QVBoxLayout(widget);
    panel->setContentsMargins(10, 8, 10, 10);
    panel->setSpacing(8);
    auto check = [this](QVBoxLayout *b, QString text, bool &v) {
        auto w = new QCheckBox(text);
        w->setChecked(v);
        b->addWidget(w);
        connect(w, &QCheckBox::clicked, this, [this, &v](bool state) {
            record();
            v = state;
            updateViews();
        });
    };
    auto slider = [this](QVBoxLayout *b, QString text, int &v, int low, int high) {
        auto h = row(b);
        auto l = new QLabel(text);
        h->addWidget(l);
        auto value = new QLabel(QString::number(v));
        h->addStretch();
        h->addWidget(value);
        auto w = new QSlider(Qt::Horizontal);
        w->setRange(low, high);
        w->setValue(v);
        b->addWidget(w);
        connect(w, &QSlider::sliderPressed, this, [this] { begin("Ajustar filtro"); });
        connect(w, &QSlider::sliderReleased, this, [this] { finish(); });
        connect(w, &QSlider::valueChanged, this, [this, &v, value, w](int a) {
            if (!w->isSliderDown())
                record();
            value->setText(QString::number(a));
            v = a;
            updateViews();
        });
    };
    auto number = [this](QVBoxLayout *b, QString name, int &v, int max) {
        auto h = row(b);
        h->addWidget(new QLabel(name));
        h->addStretch();
        auto n = new QSpinBox;
        n->setRange(1, max);
        n->setValue(v);
        n->setKeyboardTracking(false);
        h->addWidget(n);
        connect(n, &QSpinBox::valueChanged, this, [this, &v](int x) {
            record();
            v = x;
            tracks->sizeToFit();
            tick(frame);
            timer.setInterval(qRound(1000. / s.fps));
        });
    };
    if (workspace < 3 && valid()) {
        auto title = label(panel, part().name + (part().locked ? "  ·  Bloqueado" : ""));
        title->setStyleSheet("font-size:17px;font-weight:600;padding:3px;");
        if (editable() && !part().group) {
            auto color = button(panel, "Color de la pieza", [this] { paintPart(); });
            color->setObjectName("partColor");
            QPixmap sample(19, 19);
            sample.fill(part().color);
            color->setIcon(QIcon(sample));
        }
    }
    if (rigging())
        rigInspect(panel);
    if (workspace == 0 || (workspace == 2 && advanced)) {
        if (!valid())
            label(panel, "Para empezar, pulsa Añadir objeto en el panel Escena.");
        else if (editable()) {
            {
                auto precision = section(panel, "Transformación", folded);
                auto pose = s.pose(selected, frame);
                for (int j = 0; j < 3; j++) {
                    label(precision, QStringList{"Posición", "Rotación", "Escala"}[j] + "   X / Y / Z");
                    auto h = row(precision);
                    for (int i = 0; i < 3; i++) {
                        auto field = new Scrub(*this, j == 2 ? 1 : 0);
                        field->setRange(-9999, 9999);
                        field->setDecimals(3);
                        field->setSingleStep(j == 1 ? 5 : .05);
                        field->setMinimumWidth(35);
                        field->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
                        field->setButtonSymbols(QSpinBox::NoButtons);
                        field->setKeyboardTracking(false);
                        field->setValue((j == 0 ? pose.pos : j == 1 ? pose.rot : pose.size)[i]);
                        h->addWidget(field);
                        connect(field, &QDoubleSpinBox::valueChanged, this, [this, i, j](double v) {
                            if (!editable())
                                return;
                            if (!dragging)
                                record();
                            auto a = s.pose(selected, frame);
                            if (j == 2 && model->uniform && fabs(a.size[i]) > 1e-6)
                                a.size *= v / a.size[i];
                            else
                                (j == 0 ? a.pos : j == 1 ? a.rot : a.size)[i] = v;
                            transform(selected, a);
                            tracks->update();
                            updateViews();
                        });
                    }
                }
                auto resets = row(precision);
                for (int k = 0; k < 3; k++)
                    button(resets, QStringList{"Pos. 0", "Giro 0", "Esc. 1"}[k], [this, k] {
                        record("Restablecer");
                        auto a = s.pose(selected, frame);
                        if (k == 0)
                            a.pos = {};
                        if (k == 1)
                            a.rot = {};
                        if (k == 2)
                            a.size = {1, 1, 1};
                        transform(selected, a);
                        sync();
                    });
                auto proportions = new QCheckBox("Escala proporcional");
                precision->addWidget(proportions);
                proportions->setChecked(model->uniform);
                connect(proportions, &QCheckBox::clicked, this,
                        [this](bool on) { model->uniform = on; });
                if (!part().group) {
                    auto geometry = section(panel, "Malla", folded);
                    label(geometry, QString("%1 vértices    %2 caras")
                                        .arg(part().mesh.vertices.size())
                                        .arg(part().mesh.indices.size() / 3));
                    auto h = row(geometry);
                    button(h, "Subdividir", [this] {
                        record("Subdividir");
                        auto &m = part().mesh;
                        if (m.indices.size() > 600000)
                            return;
                        QList<int> ix;
                        QMap<QPair<int, int>, int> edges;
                        auto mid = [&](int a, int b) {
                            auto pair = qMakePair(qMin(a, b), qMax(a, b));
                            if (!edges.contains(pair)) {
                                edges[pair] = m.vertices.size();
                                m.vertices << ((m.vertices[a] + m.vertices[b]) / 2);
                            }
                            return edges[pair];
                        };
                        for (int j = 0; j < m.indices.size(); j += 3) {
                            int a = m.indices[j], b = m.indices[j + 1], c = m.indices[j + 2],
                                d = mid(a, b), e = mid(b, c), f = mid(c, a);
                            ix << a << d << f << d << b << e << f << e << c << d << e << f;
                        }
                        if (!part().paint3d.empty()) {
                            auto previous = part().paint3d;
                            int d = part().density();
                            m.indices = ix;
                            int next = part().density();
                            part().paint3d.clear();
                            QSet<int> faces;
                            for (auto it = previous.cbegin(); it != previous.cend(); ++it)
                                faces.insert(it.key() >> 16);
                            for (int face : faces)
                                for (int k = 0; k < 4; k++)
                                    for (int x = 0; x < next; x++)
                                        for (int y = 0; y < next - x; y++) {
                                            float u = (x + .5f) / next, v = (y + .5f) / next;
                                            float a = k == 3 ? (1 - v) * .5f : (u + (k == 1)) * .5f,
                                                  b = k == 3 ? (u + v) * .5f : (v + (k == 2)) * .5f;
                                            quint64 key =
                                                (quint64(face) << 16) | (int(a * d) << 8) | int(b * d);
                                            if (previous.contains(key))
                                                part().paint3d[part().cell(4 * face + k, u, v)] =
                                                    previous.value(key);
                                        }
                        } else
                            m.indices = ix;
                        sync();
                    });
                    button(h, "Reflejar X", [this] {
                        record("Reflejar");
                        auto &m = part().mesh;
                        for (auto &v : m.vertices)
                            v[0] *= -1;
                        for (int i = 0; i < m.indices.size(); i += 3)
                            m.indices.swapItemsAt(i, i + 1);
                        auto old = part().paint3d;
                        part().paint3d.clear();
                        int d = part().density();
                        for (auto it = old.cbegin(); it != old.cend(); ++it) {
                            auto key = it.key();
                            int x = (key >> 8) & 255, y = key & 255;
                            part().paint3d[(key & ~quint64(65535)) | (qMax(0, d - 1 - y - x) << 8) | y] =
                                it.value();
                        }
                        sync();
                    });
                }
                if (!advanced) {
                    if (workspace == 2)
                        animatePanel(panel);
                    panel->addStretch();
                    properties->setWidget(widget);
                    properties->verticalScrollBar()->setValue(scroll);
                    return;
                }
                auto par = new QComboBox;
                par->addItem("Sin padre");
                for (auto &p : s.parts)
                    par->addItem(p.name);
                par->setCurrentIndex(part().parent + 1);
                precision->addWidget(par);
                connect(par, &QComboBox::activated, this, [this](int i) { tree->relocate(i - 1); });
                if (!part().group) {
                    auto mesh = section(panel, "Geometría", folded);
                    auto vertex = new QSpinBox;
                    vertex->setPrefix("Vértice  ");
                    vertex->setRange(0, part().mesh.vertices.size() - 1);
                    mesh->addWidget(vertex);
                    for (int j = 0; j < 3; j++) {
                        auto f = new QDoubleSpinBox;
                        f->setRange(-9999, 9999);
                        f->setPrefix(QString("XYZ")[j] + QString("   "));
                        f->setSingleStep(.05);
                        f->setValue(part().mesh.vertices[0][j]);
                        mesh->addWidget(f);
                        connect(vertex, &QSpinBox::valueChanged, f, [this, f, j](int k) {
                            QSignalBlocker guard(f);
                            f->setValue(part().mesh.vertices[k][j]);
                        });
                        connect(f, &QDoubleSpinBox::valueChanged, this, [this, vertex, j](double x) {
                            record();
                            part().mesh.vertices[vertex->value()][j] = x;
                            updateViews();
                        });
                    }
                }
            }
        }
    }
    if (workspace == 1) {
        auto b = section(panel, "Material", folded);
        label(b, "Selecciona una pieza y aplica un color. Usa Mayús en la escena para elegir varias.");
        paletteEditor(b);
    }
    if (workspace == 2)
        animatePanel(panel);
    if (workspace == 3 || workspace == 4) {
        if (workspace == 3) {
            auto mode = new QComboBox;
            mode->addItems({"Pintar el modelo 3D", "Retocar un fotograma 2D"});
            mode->setCurrentIndex(surface ? 0 : 1);
            panel->addWidget(mode);
            connect(mode, &QComboBox::activated, this, [this](int i) {
                surface = !i;
                layoutMode->setCurrentIndex(surface ? 2 : 1);
                setTool(Pen);
                requestPanel();
            });
#include "touchpanel.inc"
            auto looks = section(panel, "Estilo del Sprite", folded);
#include "artpanel.inc"
            auto chips = row(s.art.kind ? section(looks, "Estilos anteriores", folded) : looks);
            const QStringList titles = {"Original", "Bosque", "Tierra"};
            const QStringList tips = {"Render clásico del proyecto", "Ciervo · tonos miel y crema",
                                      "Armadillo · marrones rojizos y sombras marcadas"};
            const QStringList bands = {"21151c 693428 ce793b f7b965 fff9e7",
                                       "623528 a56539 d58d49 edac5c ffd889",
                                       "512829 793e32 ae674a c8845e ebbA8e"};
            for (int i = 0; i < 3; ++i) {
                auto choice = new QToolButton;
                choice->setObjectName("spriteLook" + QString::number(i));
                choice->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
                QPixmap strip(50, 8);
                QPainter painter(&strip);
                int x = 0;
                for (auto c : bands[i].split(' ')) {
                    painter.fillRect(x, 0, 10, 8, QColor("#" + c));
                    x += 10;
                }
                painter.end();
                choice->setIcon(QIcon(strip));
                choice->setIconSize({50, 8});
                choice->setText(titles[i]);
                choice->setToolTip(tips[i]);
                choice->setCheckable(true);
                choice->setChecked(!s.art.kind && i == s.look);
                choice->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                chips->addWidget(choice, 1);
                connect(choice, &QToolButton::clicked, choice, [this, i, choice, titles] {
                    if (!s.art.kind && i == s.look) {
                        choice->setChecked(true);
                        return;
                    }
                    record("Estilo · " + titles[i]);
                    if (s.art.kind) {
                        s.art = {};
                        s.internal = false;
                    }
                    s.look = i;
                    if (i != 0) {
                        if (s.outlineColor != QColor("#21151c"))
                            s.adaptiveInk = false;
                        s.castShadow = i == 2;
                    }
                    requestPanel();
                    updateViews();
                });
            }
            if (s.look) {
                auto ground = new QCheckBox("Sombra en el suelo");
                ground->setObjectName("groundShadow");
                ground->setChecked(s.castShadow);
                looks->addWidget(ground);
                connect(ground, &QCheckBox::clicked, ground, [this](bool on) {
                    record("Sombra en el suelo");
                    s.castShadow = on;
                    requestPanel();
                    updateViews();
                });
                if (s.castShadow)
                    slider(looks, "Opacidad de sombra (%)", s.shadowOpacity, 0, 75);
            }
            auto strokes = section(panel, "Contorno", folded);
            if (s.art.kind) {
                auto edge = new QComboBox;
                edge->addItems({"Fuerte", "Suave", "Parcial", "Sin contorno"});
                edge->setCurrentIndex(s.art.edge);
                strokes->addWidget(edge);
                connect(edge, &QComboBox::activated, this, [this](int v) {
                    record("Estilo de contorno");
                    s.art.edge = v;
                    if (v != 3)
                        s.outline = true;
                    requestPanel();
                    updateViews();
                });
                slider(strokes, "Intensidad del contorno", s.art.line, 0, 100);
                slider(strokes, "Contorno selectivo", s.art.selective, 0, 100);
                slider(strokes, "Grosor exterior", s.width, 1, 4);
                check(strokes, "Separación interior", s.internal);
            }
            auto global = row(strokes);
            auto show = new QCheckBox("Todo el modelo");
            show->setObjectName("showOutlines");
            show->setChecked(s.outline);
            global->addWidget(show);
            global->addStretch();
            connect(show, &QCheckBox::clicked, this, [this](bool on) {
                record("Contorno del modelo");
                s.outline = on;
                requestPanel();
                updateViews();
            });
            auto swatch = [this](QHBoxLayout *line, QColor color, bool local) {
                auto target = local ? part().uid : QUuid();
                auto pick = button(
                    line, "Color…",
                    [this, color, local, target] {
                        auto chosen = QColorDialog::getColor(
                            color, this, local ? "Contorno de la pieza" : "Contorno del modelo");
                        if (!chosen.isValid() || (local && (!editable() || part().uid != target)))
                            return;
                        if (chosen == (local ? part().outlineOverride : s.outlineColor) &&
                            !(s.look && s.adaptiveInk && !local))
                            return;
                        record("Color de contorno");
                        if (local)
                            part().outlineOverride = chosen;
                        else {
                            s.outlineColor = chosen;
                            if (s.look)
                                s.adaptiveInk = false;
                        }
                        requestPanel();
                        updateViews();
                    },
                    color.name().toUpper() + " · Cambiar el color del contorno");
                QPixmap chip(16, 16);
                chip.fill(color);
                pick->setIcon(QIcon(chip));
                pick->setEnabled(s.outline && (!local || (editable() && part().outlineEnabled)));
                pick->setObjectName(local ? "pieceStrokeColor" : "modelStrokeColor");
            };
            swatch(global, s.outlineColor, false);
            if (s.look && s.outline)
                check(strokes, "Color según la luz", s.adaptiveInk);
            if (valid() && !part().group) {
                auto line = row(strokes);
                auto enabled =
                    new QCheckBox(QFontMetrics(font()).elidedText(part().name, Qt::ElideRight, 103));
                enabled->setToolTip("Contorno de " + part().name);
                enabled->setObjectName("showPieceOutline");
                enabled->setChecked(part().outlineEnabled);
                enabled->setEnabled(s.outline && editable());
                line->addWidget(enabled);
                line->addStretch();
                auto id = part().uid;
                connect(enabled, &QCheckBox::clicked, this, [this, id](bool on) {
                    if (!editable() || part().uid != id)
                        return;
                    record("Contorno de la pieza");
                    part().outlineEnabled = on;
                    requestPanel();
                    updateViews();
                });
                bool custom = part().outlineOverride.isValid();
                swatch(line, custom ? part().outlineOverride : s.outlineColor, true);
                if (custom)
                    button(strokes, "Usar color del modelo", [this, id] {
                        if (!editable() || part().uid != id)
                            return;
                        record("Restablecer contorno");
                        part().outlineOverride = QColor();
                        requestPanel();
                        updateViews();
                    })->setEnabled(s.outline && editable());
            }
            auto box = section(panel, surface ? "Pintura 3D" : "Retoque 2D", folded);
            if (surface) {
                auto toolsRow = row(box);
                for (int t = Pen; t <= (surface ? Erase : Restore); t++) {
                    auto btn = button(toolsRow, QStringList{"Pincel", "Borrar", "Restaurar"}[t - Pen],
                                      [this, t] { setTool(t); });
                    btn->setIcon(glyph(t));
                    btn->setCheckable(true);
                    btn->setChecked(tool == t);
                }
            }
            if (surface) {
                label(box, "Arrastra para pintar. Gira con el botón derecho.");
                if (advanced) {
                    auto option = [&](QString title, bool &v) {
                        auto c = new QCheckBox(title);
                        box->addWidget(c);
                        c->setChecked(v);
                        connect(c, &QCheckBox::clicked, this, [this, &v](bool val) {
                            v = val;
                            updateViews();
                        });
                    };
                    option("Forma cuadrada", square);
                    option("Radio en texeles", textureSize);
                    option("Solo pieza seleccionada", onlySelected);
                    option("Restringir a paleta", restrictPalette);
                    option("Cuadrícula 2D", uv->grid);
                    slider(box, "Dureza", hardness, 0, 100);
                    slider(box, "Intensidad", strength, 0, 100);
                    slider(box, "Tolerancia de relleno", tolerance, 0, 255);
                }
                auto flat = new QCheckBox("Pintar sin iluminación");
                flat->setChecked(unlit);
                box->addWidget(flat);
                connect(flat, &QCheckBox::clicked, this, [this](bool on) {
                    unlit = on;
                    updateViews();
                });
            } else
                check(box, "Ver fotograma anterior", onion);
            if (surface)
                layersPanel(panel);
            paletteEditor(box);
            if (surface && editable() && !part().paint3d.isEmpty())
                button(box, "Quitar pintura antigua de " + part().name, [this] {
                    if (editable()) {
                        record("Quitar pintura");
                        part().paint3d.clear();
                        sync();
                    }
                });
        }
        auto b = section(panel, workspace == 3 ? "Filtro Pixel Art" : "Hoja de sprites", folded);
        if (workspace == 4) {
            label(b, "Animación   ·   " + s.clip);
            label(b, "Estilo   ·   " +
                         (s.art.kind ? InkSettings::names().at(s.art.kind)
                                     : QStringList{"Original", "Bosque", "Tierra"}.at(s.look)) +
                         (s.look && s.castShadow ? "   + sombra" : ""));
            number(b, "Fotogramas", s.frames, 120);
            number(b, "FPS", s.fps, 60);
            number(b, "Direcciones", s.dirs, 32);
        }
        auto size = new QComboBox;
        for (int r : {32, 64, 128, 256, 512})
            size->addItem(QString("%1 × %1 px").arg(r), r);
        size->setCurrentIndex(size->findData(s.res));
        b->addWidget(size);
        connect(size, &QComboBox::activated, this, [this, size](int i) {
            record();
            s.res = size->itemData(i).toInt();
            updateViews();
        });
        if (workspace == 4) {
            check(b, "Fondo transparente", s.transparent);
            check(b, "Una fila por fotograma", s.transpose);
            button(b, "Vista previa y exportación…", [this] { preview(); })->setObjectName("primary");
            label(b, "La brújula muestra ocho ángulos fijos. Pulsa una dirección para ampliarla. La "
                     "hoja usa el giro de cámara como primera vista.");
        } else {
            gallery(b);
            auto c = section(b, "Color y contorno", folded);
            check(c, s.look ? "Limitar a la paleta del proyecto" : "Usar paleta",
                  s.look ? s.lookPalette : s.quant);
            if (!s.art.kind) {
                slider(c, "Grosor del contorno", s.width, 1, 4);
                check(c, "Bordes internos", s.internal);
                check(c, "Tramado", s.dither);
            }
            slider(c, "Brillo", s.brightness, -100, 100);
            slider(c, "Contraste", s.contrast, 0, 200);
            slider(c, "Saturación", s.saturation, 0, 200);
            if (advanced && !s.art.kind) {
                slider(c, "Colores máximos", s.limit, 2, 256);
                slider(c, "Fuerza del tramado", s.noise, 0, 50);
                slider(c, "Patrón  ·  ajedrez / franjas", s.pattern, 0, 1);
            }
        }
    }
    if (workspace == 1 || workspace == 3) {
        auto b = section(panel, "Iluminación", folded);
        slider(b, "Dirección", s.light, -90, 90);
        slider(b, "Intensidad", s.strength, 0, 150);
        if (!s.art.kind)
            slider(b, "Niveles de sombra", s.shades, 2, 16);
    }
    if ((advanced && !rigging()) || workspace == 4) {
        auto b = section(panel, "Cámara", folded);
        for (int j = 0; j < 3; j++) {
            auto n = new QDoubleSpinBox;
            n->setRange(j == 0 ? -360 : j == 1 ? -90 : .25, j == 0 ? 360 : j == 1 ? 90 : 4);
            n->setSingleStep(j == 2 ? .1 : 5);
            n->setPrefix(QStringList{"Giro   ", "Altura   ", "Zoom   "}[j]);
            n->setValue(j == 0 ? s.angle : j == 1 ? s.pitch : s.zoom);
            b->addWidget(n);
            connect(n, &QDoubleSpinBox::valueChanged, this, [this, j](double x) {
                record();
                (j == 0 ? s.angle : j == 1 ? s.pitch : s.zoom) = x;
                updateViews();
            });
        }
    }
    panel->addStretch();
    properties->setWidget(widget);
    properties->verticalScrollBar()->setValue(scroll);
}
void Studio::gallery(QVBoxLayout *panel) {
    auto b = section(panel, "Estilos", folded);
    struct ThumbnailList : QListWidget {
        std::function<void()> populate;
        void showEvent(QShowEvent *ev) override {
            QListWidget::showEvent(ev);
            if (populate && !count())
                QTimer::singleShot(0, this, populate);
        }
    };
    auto list = new ThumbnailList;
    list->setViewMode(QListView::IconMode);
    list->setResizeMode(QListView::Adjust);
    list->setMovement(QListView::Static);
    list->setIconSize({64, 64});
    list->setGridSize({103, 92});
    list->setFixedHeight(195);
    b->addWidget(list);
    QStringList names = {"8 bits",   "16 bits",      "RPG clásico", "RPG moderno",   "Isométrico",
                         "Top-down", "Sin contorno", "Borde suave", "Pocos colores", "Detallado"};
    QList<J> options;
    names.prepend("Tierra");
    names.prepend("Bosque");
    for (int i : {1, 2}) {
        Scene a;
        a.look = i;
        a.castShadow = i == 2;
        a.res = s.res;
        a.pitch = s.pitch;
        options << a.style();
    }
    for (int i = 0; i < 10; i++) {
        Scene a;
        a.outlineColor = s.outlineColor;
        a.pitch = s.pitch;
        a.res = s.res;
        switch (i) {
        case 0:
            a.res = 32;
            a.shades = 2;
            a.limit = 12;
            break;
        case 1:
            a.res = 64;
            a.dither = true;
            a.shades = 4;
            break;
        case 2:
            a.pitch = 34;
            a.dither = true;
            a.saturation = 125;
            break;
        case 3:
            a.res = 128;
            a.shades = 8;
            a.quant = false;
            break;
        case 4:
            a.pitch = 35.26;
            a.angle = 45;
            break;
        case 5:
            a.pitch = 65;
            break;
        case 6:
            a.outline = false;
            break;
        case 7:
            a.quant = false;
            a.contrast = 75;
            a.brightness = 15;
            break;
        case 8:
            a.limit = 9;
            a.shades = 3;
            break;
        case 9:
            a.res = 256;
            a.shades = 12;
            a.quant = false;
            a.internal = true;
            break;
        }
        auto style = a.style();
        if (i == 4)
            style["yaw"] = 45;
        if (i == 7)
            style["soft"] = true;
        options << style;
    }
    for (auto name : s.styles.keys()) {
        names << name;
        options << s.styles[name].toObject();
    }
    auto apply = [](Scene &a, J j) {
        a.apply(j);
        a.angle = qBound(-360., j.value("yaw").toDouble(a.angle), 360.);
        if (j.value("soft").toBool())
            a.outlineColor = "#654840";
    };
    // Resolve thumbnails only when the nested gallery is visible.
    auto loadThumbs = [this, list, options, names, apply] {
        if (!list->isVisible() || list->count())
            return;
        for (int i = 0; i < options.size(); i++) {
            Scene a = s;
            apply(a, options[i]);
            auto thumb = a.render(frame, a.angle).scaled(64, 64);
            auto it = new QListWidgetItem(QIcon(QPixmap::fromImage(thumb)), names[i], list);
            it->setToolTip(names[i]);
            it->setData(Qt::UserRole, options[i]);
        }
    };
    list->populate = loadThumbs;
    connect(list, &QListWidget::itemClicked, this, [this, apply](QListWidgetItem *item) {
        record();
        apply(s, item->data(Qt::UserRole).toJsonObject());
        sync();
    });
    button(b, "Guardar estilo…", [this] {
        auto name = QInputDialog::getText(this, "Estilo", "Nombre").trimmed();
        if (name.isEmpty())
            return;
        record();
        auto j = s.style();
        j["yaw"] = s.angle;
        s.styles[name] = j;
        sync();
    });
}
void Studio::paletteEditor(QVBoxLayout *b) {
    auto list = new QListWidget;
    list->setViewMode(QListView::IconMode);
    list->setResizeMode(QListView::Adjust);
    list->setMovement(QListView::Static);
    list->setIconSize({22, 22});
    list->setGridSize({26, 26});
    list->setFixedHeight(138);
    b->addWidget(list);
    for (auto c : s.palette) {
        QPixmap pixmap(22, 22);
        pixmap.fill(c);
        auto item = new QListWidgetItem(QIcon(pixmap), "", list);
        item->setToolTip(c.name() + (s.locks.contains(c.name()) ? " · protegido" : ""));
    }
    list->setCurrentRow(ink);
    connect(list, &QListWidget::itemClicked, this, [this, list](QListWidgetItem *it) {
        ink = list->row(it);
        if (workspace == 1 && editable()) {
            record();
            for (int i : selection)
                if (!s.parts[i].locked)
                    s.parts[i].color = s.palette[ink];
            updateViews();
            if (auto color = properties->findChild<QPushButton *>("partColor")) {
                QPixmap pm(19, 19);
                pm.fill(part().color);
                color->setIcon(QIcon(pm));
            }
        }
        if (workspace == 3) {
            brush = s.palette[ink];
            setTool(Pen);
            requestPanel();
            layoutViews();
        }
    });
    connect(list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *) {
        if (s.locks.contains(s.palette[ink].name())) {
            hint("Desbloquea el color para editarlo.");
            return;
        }
        QColor c = QColorDialog::getColor(s.palette[ink], this);
        if (c.isValid()) {
            record();
            s.palette[ink] = c;
            sync();
        }
    });
    if (!advanced)
        return;
    list->setDragDropMode(QAbstractItemView::InternalMove);
    list->setMovement(QListView::Snap);
    connect(list->model(), &QAbstractItemModel::rowsMoved, this,
            [this](QModelIndex, int a, int, QModelIndex, int b) {
                record();
                s.palette.move(a, b > a ? b - 1 : b);
                sync();
            });
    auto h = row(b);
    button(
        h, "＋",
        [this] {
            if (s.palette.size() >= 256)
                return;
            auto c = QColorDialog::getColor(s.palette[ink], this);
            if (c.isValid()) {
                record();
                s.palette << c;
                ink = s.palette.size() - 1;
                sync();
            }
        },
        "Añadir color");
    button(
        h, "−",
        [this] {
            if (s.palette.size() > 2 && !s.locks.contains(s.palette[ink].name())) {
                record();
                s.palette.removeAt(ink);
                sync();
            }
        },
        "Eliminar color");
    button(h, "Extraer…", [this] {
        auto file = QFileDialog::getOpenFileName(
            this, "Extraer paleta", "", "Imágenes (*.png *.jpg *.bmp *.webp);;Paleta GIMP (*.gpl)");
        if (file.isEmpty())
            return;
        QList<QColor> colors;
        if (file.endsWith(".gpl", Qt::CaseInsensitive)) {
            QFile input(file);
            if (!input.open(QIODevice::ReadOnly))
                return;
            while (!input.atEnd() && colors.size() < 256) {
                auto words = input.readLine().simplified().split(' ');
                if (words.size() < 3)
                    continue;
                bool ok = false;
                int r = words[0].toInt(&ok);
                if (!ok)
                    continue;
                QColor c(r, words[1].toInt(), words[2].toInt());
                if (c.isValid())
                    colors << c;
            }
        } else {
            QImage img(file);
            if (img.isNull())
                return;
            img = img.scaled(256, 256, Qt::KeepAspectRatio);
            QMap<QRgb, int> freq;
            for (int y = 0; y < img.height(); y++)
                for (int x = 0; x < img.width(); x++)
                    if (qAlpha(img.pixel(x, y)) > 128)
                        freq[img.pixel(x, y)]++;
            auto keys = freq.keys();
            std::sort(keys.begin(), keys.end(),
                      [&](QRgb a, QRgb b) { return freq.value(a) > freq.value(b); });
            for (auto rgb : keys.mid(0, 32))
                colors << QColor(rgb);
        }
        if (colors.size() < 2) {
            hint("La paleta necesita al menos dos colores.");
            return;
        }
        record();
        s.replacePalette(colors);
        sync();
    });
    button(b, "Bloquear o desbloquear color", [this] {
        record();
        QString k = s.palette[ink].name();
        if (s.locks.contains(k)) {
            s.locks.remove(k);
            hint("Color desbloqueado");
        } else {
            s.locks[k] = true;
            hint("Color protegido al generar o sustituir la paleta");
        }
        sync();
    });
    button(b, "Guardar grupo de colores…", [this] {
        auto name = QInputDialog::getText(this, "Paleta", "Nombre del grupo o variante").trimmed();
        if (name.isEmpty())
            return;
        record();
        A colors;
        for (auto c : s.palette)
            colors.append(c.name());
        s.variants[name] = colors;
        sync();
    });
    if (!s.variants.isEmpty()) {
        auto combo = new QComboBox;
        combo->addItem("Cargar variante…");
        combo->addItems(s.variants.keys());
        b->addWidget(combo);
        connect(combo, &QComboBox::activated, this, [this, combo](int i) {
            if (!i)
                return;
            QList<QColor> colors;
            for (auto c : s.variants.value(combo->currentText()).toArray()) {
                QColor q(c.toString());
                if (q.isValid())
                    colors << q;
            }
            if (colors.size() >= 2) {
                record();
                s.replacePalette(colors);
                sync();
            }
        });
    }
    button(b, "Generar tonos del color", [this] {
        record();
        auto c = s.palette[ink];
        QList<QColor> tones;
        for (int i = 0; i < 16; i++)
            tones << c.lighter(28 + 10 * i);
        s.replacePalette(tones);
        sync();
    });
}
void Studio::createClip() {
    stop();
    QDialog d(this);
    d.setWindowTitle("Crear animación");
    auto b = new QVBoxLayout(&d);
    d.setMinimumWidth(320);
    label(b, "Nombre de la animación");
    auto name = new QLineEdit;
    name->setPlaceholderText("Saludo");
    b->addWidget(name);
    auto duration = new QSpinBox;
    duration->setRange(1, 120);
    duration->setValue(12);
    duration->setSuffix(" fotogramas");
    b->addWidget(duration);
    auto msg = label(b, "Cada movimiento guardará una pose en el cuadro actual.");
    button(b, "Crear", [&] {
        auto text = name->text().trimmed();
        if (!Scene::safe(text) || s.names().contains(text, Qt::CaseInsensitive)) {
            msg->setText("Usa un nombre nuevo con letras, números, espacios o guiones.");
            return;
        }
        d.accept();
    })->setObjectName("primary");
    if (!d.exec())
        return;
    if (!rigging())
        tabs->setCurrentIndex(2);
    else
        rigModeChanged(2);
    recording->setChecked(true);
    autoKey = true;
    tracks->chosen.clear();
    switchClip(name->text().trimmed(), duration->value());
    setTool(Move);
}
void Studio::animatePanel(QVBoxLayout *panel) {
    auto b = section(panel, "Animación", folded);
    button(b, "＋ Crear animación", [this] { createClip(); })->setObjectName("primary");
    label(b, "Elige un cuadro y mueve una pieza. Con Grabar poses, cada cambio crea una pose. Pulsa "
             "Espacio para reproducir.");
    for (int i = 0; i < 2; i++) {
        auto h = row(b);
        h->addWidget(new QLabel(i ? "FPS" : "Fotogramas"));
        h->addStretch();
        auto n = new QSpinBox;
        n->setRange(1, i ? 60 : 120);
        n->setValue(i ? s.fps : s.frames);
        n->setKeyboardTracking(false);
        h->addWidget(n);
        connect(n, &QSpinBox::valueChanged, this, [this, i](int v) {
            record();
            (i ? s.fps : s.frames) = v;
            timer.setInterval(qRound(1000. / s.fps));
            tracks->sizeToFit();
            tick(frame);
        });
    }
    auto ease = new QComboBox;
    ease->addItems({"Interpolación lineal", "Entrada y salida suaves"});
    ease->setCurrentIndex(s.smooth);
    b->addWidget(ease);
    connect(ease, &QComboBox::activated, this, [this](int i) {
        record();
        s.smooth = i;
        updateViews();
        requestPanel();
    });
    if (!valid())
        return;
    auto p = section(panel, "Poses", folded);
    auto copy = [this] {
        clipboard.clear();
        for (int i = 0; i < s.parts.size(); i++)
            clipboard[s.parts[i].name] = s.pose(i, frame);
    };
    auto paste = [this](bool mirror) {
        if (clipboard.empty())
            return;
        record();
        for (int i = 0; i < s.parts.size(); i++) {
            QString name = s.parts[i].name;
            if (mirror && (name.endsWith(" I") || name.endsWith(" D")))
                name[name.size() - 1] = name.endsWith(" I") ? 'D' : 'I';
            if (!clipboard.contains(name))
                continue;
            auto a = clipboard[name];
            if (mirror) {
                a.pos[0] *= -1;
                a.rot[1] *= -1;
                a.rot[2] *= -1;
            }
            key(i, frame, a.data());
        }
        sync();
    };
    auto h = row(p);
    button(h, "Copiar", copy);
    button(h, "Pegar", [paste] { paste(false); });
    button(p, "Reflejar pose", [copy, paste] {
        copy();
        paste(true);
    });
    button(p, "Cerrar ciclo", [this] {
        record();
        for (int i = 0; i < s.parts.size(); i++)
            key(i, s.frames - 1, s.pose(i, 0).data());
        sync();
    });
    button(p, "Restablecer pieza", [this] {
        if (editable()) {
            record();
            key(selected, frame, Pose{part().pos, part().rot, part().size}.data());
            sync();
        }
    });
    auto rig = section(panel, "Articulaciones", folded);
    auto show = new QCheckBox("Mostrar a través del modelo");
    show->setChecked(bones);
    rig->addWidget(show);
    connect(show, &QCheckBox::clicked, this, [this](bool on) {
        bones = on;
        updateViews();
    });
    button(rig, "Seleccionar cadena", [this] {
        for (int i = selected; i >= 0; i = s.parts[i].parent)
            selection.insert(i);
        sceneTree();
    });
    if (advanced) {
        button(rig, "Mover con IK", [this] {
            setTool(IK);
            layoutViews();
        });
        button(p, "Invertir claves en el tiempo", [this] {
            record();
            for (auto &a : s.parts)
                if (!a.locked) {
                    auto k = a.keys.value(s.clip).toObject();
                    J out;
                    for (auto f : k.keys())
                        out[f.toInt() < s.frames ? QString::number(s.frames - 1 - f.toInt()) : f] = k[f];
                    a.keys[s.clip] = out;
                }
            sync();
        });
        auto curves = section(panel, "Curva de interpolación", folded);
        auto canvas = new CurveEditor(*this);
        curves->addWidget(canvas);
        label(curves, "Arrastra los puntos para ajustar la entrada y salida de todas las claves.");
        label(p, "Mayús para seleccionar rombos. Copia y pega con ⌘C y ⌘V. Pulsa D para duplicar.");
    }
}
void Studio::preview() {
    stop();
    if (qint64(s.res) * s.res * s.frames * s.dirs > 64000000) {
        QMessageBox::information(this, "Hoja demasiado grande",
                                 "Reduce los cuadros, las vistas o la resolución.");
        return;
    }
    QDialog dialog(this);
    dialog.resize(720, 650);
    dialog.setWindowTitle("Vista previa · " + s.clip);
    auto panel = new QVBoxLayout(&dialog);
    auto info = label(panel, "Generando la hoja completa…");
    auto image = new QLabel;
    image->setAlignment(Qt::AlignCenter);
    image->setMinimumSize(300, 260);
    panel->addWidget(image, 1);
    auto loose = new QCheckBox("Incluir un PNG por fotograma y dirección");
    loose->setChecked(true);
    panel->addWidget(loose);
    auto go = button(panel, "Exportar PNG y JSON", [&] { dialog.accept(); });
    go->setObjectName("primary");
    go->setEnabled(false);
    QFutureWatcher<QPair<QImage, QString>> job;
    connect(&job, &QFutureWatcherBase::finished, &dialog, [&] {
        auto result = job.result();
        auto img = result.first;
        if (img.isNull()) {
            info->setText(result.second);
            return;
        }
        info->setText(QString("%1   ·   %2 × %3 px   ·   %4 vistas   ·   %5 FPS")
                          .arg(s.clip)
                          .arg(img.width())
                          .arg(img.height())
                          .arg(s.dirs)
                          .arg(s.fps));
        image->setPixmap(QPixmap::fromImage(img.scaled(670, 480, Qt::KeepAspectRatio)));
        go->setEnabled(true);
    });
    job.setFuture(QtConcurrent::run([scene = s] {
        QTemporaryDir temp;
        if (!temp.isValid())
            return qMakePair(QImage(), QString("Falta espacio temporal"));
        auto error = scene.exportSheet(temp.path());
        return qMakePair(QImage(temp.filePath(scene.clip + ".png")), error);
    }));
    if (dialog.exec())
        exportFrames(loose->isChecked());
}
void Studio::runCommand() {
    QDialog d(this);
    d.setWindowTitle("Buscar comandos");
    d.resize(390, 430);
    auto panel = new QVBoxLayout(&d);
    auto text = new QLineEdit;
    panel->addWidget(text);
    text->setPlaceholderText("Escribe una herramienta o acción…");
    auto list = new QListWidget;
    panel->addWidget(list);
    auto filter = [&] {
        list->clear();
        for (auto name : commands.keys())
            if (name.contains(text->text(), Qt::CaseInsensitive)) {
                auto item = new QListWidgetItem(
                    name + "    " + commands[name]->shortcut().toString(QKeySequence::NativeText), list);
                item->setData(Qt::UserRole, name);
            }
        list->setCurrentRow(0);
    };
    connect(text, &QLineEdit::textChanged, &d, filter);
    connect(text, &QLineEdit::returnPressed, &d, &QDialog::accept);
    connect(list, &QListWidget::itemActivated, &d, &QDialog::accept);
    filter();
    if (d.exec() && list->currentItem()) {
        auto action = commands[list->currentItem()->data(Qt::UserRole).toString()];
        model->setFocus();
        action->setEnabled(true);
        action->trigger();
    }
}
void Studio::guideStep(int step) {
    static QStringList help = {"Selecciona la cabeza del castor en el visor 3D.",
                               "Arrastra el centro blanco o una flecha de color para mover la pieza.",
                               "Pulsa Crear animación. Mueve la pieza en dos cuadros y pulsa Espacio.",
                               "Selecciona un estilo y compara las dos vistas.",
                               "Pulsa Vista previa y exportación para guardar la hoja."};
    tutorialStep = step;
    auto next = findChild<QPushButton *>("nextStep");
    if (!next) {
        next = new QPushButton;
        next->setObjectName("nextStep");
        statusBar()->addPermanentWidget(next);
        connect(next, &QPushButton::clicked, this, [this] { guideStep(tutorialStep + 1); });
    }
    if (step >= help.size()) {
        tutorialStep = -1;
        next->hide();
        hint("Guía terminada");
        return;
    }
    tabs->setCurrentIndex(QList<int>{0, 0, 2, 3, 4}[step]);
    if (step == 1)
        setTool(Move);
    if (step == 3) {
        layoutMode->setCurrentIndex(2);
        layoutViews();
    }
    next->show();
    next->setText(step == 4 ? "Finalizar" : "Siguiente  ›");
    tip->setText(QString("%1 / 5    ").arg(step + 1) + help[step]);
}
void Studio::showStart() {
    QDialog d(this);
    d.setWindowTitle("Pixel Studio");
    auto box = new QHBoxLayout(&d);
    box->setContentsMargins(26, 24, 26, 24);
    box->setSpacing(32);
    auto art = new QLabel;
    Scene example;
    example.beaver();
    example.illustrate(3);
    example.frameSprite(1);
    art->setPixmap(QPixmap::fromImage(example.render(1, example.angle).scaled(232, 232)));
    box->addWidget(art);
    auto panel = new QVBoxLayout;
    panel->setSpacing(9);
    box->addLayout(panel);
    auto title = label(panel, "Pixel Studio");
    title->setStyleSheet("font-size:25px;font-weight:600;");
    label(panel, "Modelado y animación 3D para sprites");
    auto option = [&](QString text, Fn fn) {
        return button(panel, text, [&d, fn] {
            d.accept();
            fn();
        });
    };
    option("Probar estilos de pixel art", [this] {
        if (!load(1))
            return;
        s.frameSprite(1);
        surface = true;
        tabs->setCurrentIndex(3);
        select(2);
        layoutMode->setCurrentIndex(8);
        sync();
    })->setObjectName("primary");
    option("Abrir el castor de ejemplo", [this] { load(1); });
    auto sample = QDir(QCoreApplication::applicationDirPath())
                      .absoluteFilePath("../../../Samples/Castor-Rig.ps3d");
    if (QFileInfo::exists(sample))
        option("Probar rig y caminata", [this, sample] {
            load(2, sample);
            if (path != sample || dirty)
                return;
            path.clear();
            tabs->setCurrentIndex(5);
            rigModeChanged(2);
            chooseBone(s.rig.index("Mano I"));
        });
    option("Aprender con el castor", [this] {
        load(1);
        guideStep(0);
    });
    option("Nuevo proyecto", [this] { load(0); });
    option("Abrir proyecto…", [this] { load(2); });
    option("Importar modelo 3D…", [this] {
        auto file = QFileDialog::getOpenFileName(this, "Importar geometría", "",
                                                 "3D (*.obj *.glb *.gltf *.fbx *.dae *.stl *.ply)");
        if (file.isEmpty())
            return;
        Scene next;
        next.illustrate(3);
        if (!next.loadModel(file)) {
            QMessageBox::warning(this, "Error", "No se encontraron triángulos válidos");
            return;
        }
        if (!discard())
            return;
        stop();
        clipboard.clear();
        tracks->chosen.clear();
        tracks->buffer.clear();
        s = next;
        resetHistory();
        selection.clear();
        selected = 0;
        frame = 0;
        dirty = true;
        path.clear();
        tabs->setCurrentIndex(0);
        sync();
    });
    option("Crear personaje · plantilla simple", [this] {
        if (!discard())
            return;
        stop();
        clipboard.clear();
        tracks->chosen.clear();
        tracks->buffer.clear();
        s = Scene();
        s.illustrate(3);
        s.add("Cilindro");
        s.parts[0].name = "Torso";
        s.parts[0].size = V(.55, .8, .45);
        s.add("Esfera");
        s.parts[1].name = "Cabeza";
        s.parts[1].parent = 0;
        s.parts[1].pos[1] = 1.15;
        for (int sign : {-1, 1})
            for (int j = 0; j < 2; j++) {
                s.add("Cilindro");
                auto &a = s.parts.last();
                a.parent = 0;
                a.name = QString(j ? "Pierna" : "Brazo") + (sign < 0 ? " I" : " D");
                a.pos = V(sign * (j ? .28 : .75), j ? -1.25 : 0, 0);
                a.size = V(.17, .5, .17);
            }
        resetHistory();
        selection.clear();
        selected = 0;
        frame = 0;
        dirty = true;
        path.clear();
        tabs->setCurrentIndex(0);
        sync();
    });
    auto recent = prefs.value("recent").toStringList();
    if (!recent.empty())
        label(panel, "Recientes");
    for (auto name : recent)
        if (QFile::exists(name))
            option(QFileInfo(name).fileName(), [this, name] { load(2, name); });
    d.exec();
}
#include "looktests.h"
#include "inktests.h"
#include "regression.h"
#include "rigtests.h"
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    Studio w;
    if (app.arguments().contains("--ink-test")) {
        int code = testInk(w);
        qInfo() << "Ink result" << code;
        return code;
    }
    if (app.arguments().contains("--rig-test")) {
        w.show();
        int result = testRig(w);
        qInfo() << "Rig result" << result;
        return result;
    }
    if (app.arguments().contains("--look-test"))
        return testLooks(w);
    if (app.arguments().contains("--history")) {
        w.show();
        return regression(w);
    }
    w.show();
    app.processEvents();
    if (app.arguments().contains("--preview")) {
        w.s.look = 1;
        w.advanced = false;
        w.advancedMode->setChecked(false);
        w.workspaceChanged(0);
        QTimer::singleShot(120, [&] {
            if (auto d = app.activeModalWidget()) {
                d->grab().save("/tmp/welcome.png");
                d->close();
            }
        });
        w.showStart();
        for (int i = 0; i < 6; i++) {
            w.tabs->setCurrentIndex(i);
            if (!i) {
                w.select(2);
                w.setTool(Move);
            }
            app.processEvents();
            app.processEvents();
            if (i == 2) {
                w.switchClip("Saludo", 12);
                for (int f : {0, 5, 11}) {
                    auto pose = w.s.pose(2, f);
                    pose.rot[2] = f == 5 ? -23 : 0;
                    w.key(2, f, pose.data());
                }
                w.tick(5);
                w.setTool(Rotate);
                app.processEvents();
                QFile sample("/tmp/Saludo.ps3d");
                if (!sample.open(QIODevice::WriteOnly))
                    return 40;
                sample.write(QJsonDocument(w.s.json()).toJson(QJsonDocument::Compact));
                sample.close();
            }
            if (i == 3) {
                w.layoutMode->setCurrentIndex(2);
                w.tick(0);
                w.model->settle.stop();
                w.model->previewMotion = false;
                w.model->repaint();
                auto center = w.model->center(2);
                w.model->painted = 2;
                w.stamped.clear();
                w.model->start = center - QPointF(16, 18);
                w.brush = QColor("#ffe9b8");
                w.radius = 8;
                w.requestPanel();
                w.model->stroke(center + QPointF(16, -18));
                w.model->hover = center + QPointF(16, -18);
                app.processEvents();
            }
            if (i == 3) {
                w.layoutMode->setCurrentIndex(7);
                app.processEvents();
                w.grab().toImage().scaledToWidth(1100, Qt::SmoothTransformation).save("/tmp/uv5.png");
                w.layoutMode->setCurrentIndex(2);
                app.processEvents();
            }
            w.grab()
                .toImage()
                .scaledToWidth(1100, Qt::SmoothTransformation)
                .save(QString("/tmp/studio%1.png").arg(i));
        }
        return 0;
    }
    if (app.arguments().contains("--test")) {
        QTemporaryDir dir;
        if (!dir.isValid())
            return 12;
        w.tabs->setCurrentIndex(2);
        w.select(2);
        w.switchClip("Saludo", 12);
        w.insert(false);
        w.tick(10);
        auto pose = w.s.pose(2, 10);
        pose.pos[0] += 1;
        pose.rot[2] += 20;
        w.record();
        w.transform(2, pose);
        if (std::abs(w.s.pose(2, 5).pos.x() - .5) > .01)
            return 13;
        w.history(true);
        if (w.s.pose(2, 5).pos.x() > .01)
            return 14;
        w.history(false);
        w.tabs->setCurrentIndex(3);
        app.processEvents();
        if (w.toolActions[Vertex]->isVisible())
            return 20;
        w.setTool(Pen);
        w.pixel->paintPixel(w.pixel->area.center());
        if (w.s.paint.empty())
            return 15;
        w.s.parts[2].color = QColor("#ee8866");
        w.s.apply(J{{"res", 128}, {"shades", 2}});
        if (w.s.res != 128 || w.s.shades != 2)
            return 38;
        w.s.res = 64;
        Scene reload;
        if (!reload.read(w.s.json()) || reload.clip != "Saludo")
            return 16;
        w.tabs->setCurrentIndex(4);
        app.processEvents();
        if (w.compass->isHidden())
            return 17;
        if (!reload.exportSheet(dir.path()).isEmpty())
            return 18;
        QImage result(dir.filePath("Saludo.png"));
        if (result.size() != QSize(768, 512) || !result.hasAlphaChannel())
            return 19;
        w.tabs->setCurrentIndex(0);
        w.select(2);
        w.setTool(Vertex);
        app.processEvents();
        if (!w.advanced || !w.toolActions[Vertex]->isVisible())
            return 21;
        w.tabs->setCurrentIndex(2);
        app.processEvents();
        w.tabs->setCurrentIndex(3);
        app.processEvents();
        w.tabs->setCurrentIndex(4);
        app.processEvents();
        auto custom = w.s;
        custom.transpose = true;
        custom.transparent = false;
        custom.dirs = 2;
        custom.frames = 3;
        if (!custom.exportSheet(dir.path(), true).isEmpty())
            return 30;
        QImage sheet(dir.filePath("Saludo.png"));
        if (sheet.size() != QSize(128, 192) || sheet.pixelColor(0, 0) != QColor(Qt::white))
            return 31;
        QFile metadata(dir.filePath("Saludo.json"));
        if (!metadata.open(QIODevice::ReadOnly))
            return 32;
        auto data = QJsonDocument::fromJson(metadata.readAll()).object()["frames"].toArray();
        if (data.size() != 6 || data.at(1).toObject()["y"].toInt() != 64)
            return 33;
        return check(dir.path());
    }
    QTimer::singleShot(0, &w, &Studio::showStart);
    return app.exec();
}
