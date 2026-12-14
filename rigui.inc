void Studio::setupRig(QBoxLayout *top, QBoxLayout *controls) {
    auto pane = new QWidget;
    explorers->addWidget(pane);
    auto l = new QVBoxLayout(pane);
    rigSearch->setPlaceholderText("Buscar hueso");
    rigSearch->setClearButtonEnabled(true);
    l->addWidget(rigSearch);
    l->addWidget(rigTree, 1);
    l->addWidget(boneActions);
    rigTree->setColumnCount(3);
    rigTree->setHeaderHidden(true);
    rigTree->setIndentation(10);
    rigTree->setIconSize({15, 15});
    auto h = rigTree->header();
    h->setStretchLastSection(false);
    h->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int i : {1, 2}) {
        h->setSectionResizeMode(i, QHeaderView::Fixed);
        rigTree->setColumnWidth(i, 24);
    }
    rigTree->setDragDropMode(QAbstractItemView::DragDrop);
    rigTree->setDefaultDropAction(Qt::CopyAction);
    rigTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    auto foot = new QHBoxLayout(boneActions);
    foot->setContentsMargins(0, 0, 0, 0);
    button(foot, "Añadir hueso", [this] { rigAdd(false); })->setIcon(glyph(12));
    button(foot, "", [this] { rigDelete(); }, "Eliminar hueso")->setIcon(glyph(23));
    modes->addItems({"Editar esqueleto", "Vincular modelo", "Posar personaje"});
    top->insertWidget(0, modes);
    connect(modes, &QComboBox::activated, this, &Studio::rigModeChanged);
    auto menu = menuBar()->addMenu("Rigging");
    for (int i = 0; i < 3; i++)
        menu->addAction(modes->itemText(i), [this, i] {
            tabs->setCurrentIndex(5);
            rigModeChanged(i);
        });
    menu->addSeparator();
    menu->addAction("Añadir hueso", [this] {
        tabs->setCurrentIndex(5);
        rigModeChanged(0);
        rigAdd(false);
    });
    menu->addAction("Dibujar hueso", [this] {
        tabs->setCurrentIndex(5);
        rigModeChanged(0);
        drawing = true;
        rigHint();
        updateViews();
    });
    controls->addWidget(poses);
    poses->setMinimumContentsLength(10);
    poses->setMaximumWidth(170);
    poseApply = button(controls, "Aplicar pose", [this] { rigPose(6); });
    rigPanel = [this] { requestPanel(); };
    chooseBone = [this](int i) {
        if (!s.rig.valid(i))
            return;
        bone = i;
        pendingLinks.clear();
        scope = 0;
        rigTreeSync();
        requestPanel();
        updateViews();
        tracks->update();
        if (rigMode == 2)
            trackArea->ensureVisible(0, (i + 1) * Tracks::heightRow + 12, 0, 12);
        rigHint();
    };
    connect(rigSearch, &QLineEdit::textChanged, this, [this] { rigTreeSync(); });
    connect(rigTree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item, int col) {
        int i = item->data(0, Qt::UserRole).toInt();
        if (!s.rig.valid(i))
            return;
        if (col) {
            rigChange(col == 1 ? "Visibilidad" : "Bloqueo", [&] {
                auto &b = s.rig.bones[i];
                if (col == 1)
                    b.visible = !b.visible;
                else
                    b.locked = !b.locked;
            });
            return;
        }
        joints.clear();
        for (auto node : rigTree->selectedItems())
            joints.insert(node->data(0, Qt::UserRole).toInt() * 2 + 1);
        if (joints.size() < 2)
            joints.clear();
        endpoint = 1;
        chooseBone(i);
    });
    rigTree->drop = [this](int i, QSet<int> parts) {
        if (rigMode == 1 && !parts.empty() && s.rig.valid(i)) {
            bone = i;
            bindPieces(i, parts);
        } else if (rigMode == 0 && parts.empty() && canBone() && !s.rig.descends(i, bone))
            rigChange("Cambiar padre", [&] { s.rig.connectTo(bone, i, false); });
    };
}
void Studio::rigModeChanged(int mode) {
    stop();
    if (guide >= 0 || model->drag >= 10)
        model->abort();
    rigMode = mode;
    modes->setCurrentIndex(mode);
    scope = 0;
    drawing = binding = weightPaint = false;
    pendingLinks.clear();
    joints.clear();
    tracks->chosen.clear();
    tracks->buffer.clear();
    bool pose = mode == 2;
    boneActions->setVisible(mode == 0);
    bar->setVisible(mode != 1);
    trackArea->setVisible(pose);
    bottom->setVisible(pose);
    recording->setVisible(pose);
    poses->setVisible(pose);
    poseApply->setVisible(pose);
    if (pose)
        resizeDocks({bottom}, {185}, Qt::Vertical);
    for (int i = 0; i <= 12; i++)
        toolActions[i]->setVisible(i == Move || i == Rotate || i == Scale || i == Joint ||
                                   (i == IK && pose));
    setTool(pose ? IK : Joint);
    layoutMode->setCurrentIndex(pose ? 2 : 0);
    properties->verticalScrollBar()->setValue(0);
    rigHint();
    sync();
}
void Studio::rigTreeSync() {
    auto &r = s.rig;
    if (!hasBone()) {
        bone = 0;
        joints.clear();
    }
    QSignalBlocker guard(rigTree);
    int scroll = rigTree->verticalScrollBar()->value();
    QSet<QString> collapsed;
    for (QTreeWidgetItemIterator it(rigTree); *it; ++it)
        if ((*it)->childCount() && !(*it)->isExpanded())
            collapsed.insert((*it)->text(0));
    rigTree->clear();
    QList<QTreeWidgetItem *> nodes;
    static QIcon normal = boneIcon("#c4c4c6"), active = boneIcon("#ffc05e"),
                 control = boneIcon("#7edfb1");
    for (int i = 0; i < r.bones.size(); ++i) {
        auto &b = r.bones.at(i);
        auto item =
            new QTreeWidgetItem(QStringList{b.name, b.visible ? "●" : "○", b.locked ? "×" : "·"});
        item->setIcon(0, i == bone ? active : b.controller ? control : normal);
        item->setToolTip(0, b.name);
        item->setToolTip(1, "Mostrar u ocultar");
        item->setToolTip(2, b.locked ? "Desbloquear" : "Bloquear");
        item->setData(0, Qt::UserRole, i);
        nodes << item;
    }
    bool filtering = !rigSearch->text().isEmpty();
    for (int i = 0; i < nodes.size(); ++i) {
        int p = r.bones.at(i).parent;
        if (p < 0 || filtering)
            rigTree->addTopLevelItem(nodes[i]);
        else
            nodes[p]->addChild(nodes[i]);
    }
    for (int i = 0; i < nodes.size(); ++i) {
        auto item = nodes[i];
        item->setExpanded(!collapsed.contains(item->text(0)));
        item->setHidden(!item->text(0).contains(rigSearch->text(), Qt::CaseInsensitive));
        item->setSelected(i == bone || joints.contains(2 * i) || joints.contains(2 * i + 1));
    }
    rigTree->verticalScrollBar()->setValue(scroll);
    auto name = poses->currentText();
    poses->clear();
    poses->addItems(r.library.keys());
    if (r.library.contains(name))
        poses->setCurrentText(name);
    poseApply->setEnabled(poses->count());
    poses->setPlaceholderText("Poses guardadas");
}
void Studio::rigChange(QString title, Fn fn) {
    if (guide >= 0)
        return;
    stop();
    begin(title);
    fn();
    finish();
    sync();
    rigHint();
}
void Studio::rigAdd(bool extend) {
    if (rigMode != 0)
        return;
    rigChange(extend ? "Extender hueso" : "Añadir hueso", [&] {
        auto &r = s.rig;
        int p = extend && hasBone() ? bone : -1;
        V a = p >= 0 ? r.bones.at(p).b : r.pivot;
        V d = p >= 0 ? (a - r.bones.at(p).a).normalized() : V(0, 1, 0);
        if (d.isNull())
            d = V(0, 1, 0);
        bone = r.add("", a, a + d * .35, p);
        endpoint = 1;
        scope = 0;
        joints.clear();
        if (rigSymmetry && p >= 0 && r.opposite(p) >= 0)
            r.mirror(bone);
    });
}
void Studio::rigDelete() {
    if (rigMode != 0 || !canBone())
        return;
    rigChange("Eliminar hueso", [&] {
        s.rigBackup = s.rig.json();
        int p = s.rig.bones.at(bone).parent;
        s.rig.remove(bone);
        bone = qMax(0, p > bone ? p - 1 : p);
        joints.clear();
        tracks->chosen.clear();
        tracks->buffer.clear();
    });
}
void Studio::rigTemplate(int type) {
    rigChange("Generar esqueleto", [&] {
        if (!s.rig.bones.empty())
            s.rigBackup = s.rig.json();
        s.generateRig(type);
        bone = 0;
        scope = 0;
        joints.clear();
    });
}
void Studio::rigPose(int action) {
    if (!hasBone())
        return;
    auto &r = s.rig;
    if (action == 2) {
        poseBuffer = r.snapshot(s.clip, frame);
        hint("Pose copiada");
        return;
    }
    QString name;
    if (action == 5) {
        name = QInputDialog::getText(this, "Guardar pose", "Nombre de la pose").trimmed();
        if (name.isEmpty())
            return;
    }
    rigChange("Pose del personaje", [&] {
        if (action <= 1) {
            for (int i = 0; i < r.bones.size(); i++)
                if (action == 1 || i == bone)
                    r.bones[i].put(s.clip, frame, Pose{{}, {}, {1, 1, 1}}.data(), autoKey);
        } else if (action == 3)
            r.paste(poseBuffer, s.clip, frame, autoKey);
        else if (action == 4)
            r.paste(r.snapshot(s.clip, frame), s.clip, frame, autoKey, true);
        else if (action == 5)
            r.library[name] = r.snapshot(s.clip, frame);
        else if (action == 6)
            r.paste(r.library.value(poses->currentText()).toObject(), s.clip, frame, autoKey);
    });
    if (action == 5)
        poses->setCurrentText(name);
}
void Studio::rigInspect(QVBoxLayout *panel) {
    auto &r = s.rig;
    auto option = [this](QBoxLayout *box, QString title, bool &value, Fn after = {}) {
        auto c = new QCheckBox(title);
        c->setChecked(value);
        box->addWidget(c);
        connect(c, &QCheckBox::clicked, c, [this, &value, after](bool x) {
            value = x;
            if (after)
                after();
            updateViews();
            rigHint();
        });
    };
    auto selectBox = [this](QBoxLayout *box, QStringList list, int index, std::function<void(int)> fn) {
        auto c = new QComboBox;
        c->addItems(list);
        c->setCurrentIndex(index);
        box->addWidget(c);
        c->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        connect(c, &QComboBox::activated, c, fn);
        return c;
    };
    auto slider = [this](QBoxLayout *box, QString name, int &value, int min, int max) {
        auto line = row(box);
        line->addWidget(new QLabel(name));
        auto w = new QSlider(Qt::Horizontal);
        w->setRange(min, max);
        w->setValue(value);
        line->addWidget(w, 1);
        auto text = new QLabel(QString::number(value));
        line->addWidget(text);
        connect(w, &QSlider::valueChanged, w, [this, &value, text](int v) {
            value = v;
            text->setText(QString::number(v));
            updateViews();
        });
    };
    auto number = [this](QBoxLayout *box, double current, double low, double high,
                         std::function<void(float)> fn) {
        auto w = new QDoubleSpinBox;
        w->setDecimals(3);
        w->setSingleStep(.025);
        w->setRange(low, high);
        w->setValue(current);
        w->setButtonSymbols(QAbstractSpinBox::NoButtons);
        w->setMinimumWidth(42);
        box->addWidget(w);
        connect(w, &QDoubleSpinBox::editingFinished, w, [this, w, fn, current] {
            if (fabs(w->value() - current) > .00051)
                rigChange("Ajuste del hueso", [&] { fn(w->value()); });
        });
    };
    if (guide >= 0) {
        label(panel, QString("Paso %1 de 16").arg(guide + 1));
        label(panel, steps.value(guide))->setStyleSheet("font-size:16px;font-weight:bold;");
        label(panel, guideSide ? "Vista lateral. Pulsa para ajustar la profundidad o conserva el centro."
                               : "Vista frontal. Pulsa sobre el personaje.");
        if (guideSide)
            button(panel, "Conservar profundidad", [this] { guideNext(); });
        button(panel, "Omitir punto", [this] {
            landmarks.remove(guide);
            guideNext();
        });
        button(panel, "Cancelar", [this] { model->abort(); });
        return;
    }
    if (rigMode == 0) {
        selectBox(panel,
                  {"Editar articulaciones", "Ajustar solo el esqueleto", "Mover personaje completo",
                   "Cambiar punto de origen"},
                  scope, [this](int i) {
                      scope = i;
                      drawing = false;
                      joints.clear();
                      setTool(i ? Move : Joint);
                      requestPanel();
                      rigHint();
                  });
        if (scope)
            label(panel, scope == 1   ? "La malla se queda quieta."
                         : scope == 2 ? "El modelo y los huesos se mueven juntos."
                                      : "Coloca el centro de giro y escala.");
        if (r.animated()) {
            label(panel, "Este rig tiene poses. Cambiar su estructura puede alterar la animación. Las "
                         "claves se conservan por hueso.");
            button(panel, "Conservar copia del rig",
                   [this] { rigChange("Copia del rig", [&] { s.rigBackup = s.rig.json(); }); });
        }
        if (!s.rigBackup.empty() && hasBone())
            button(panel, "Adaptar animaciones de la copia", [this] {
                int total = 0;
                rigChange("Adaptar animaciones", [&] {
                    Rig previous;
                    if (previous.read(s.rigBackup))
                        total = s.rig.transfer(previous);
                });
                hint(QString("%1 claves o ajustes aplicados a huesos con el mismo nombre.").arg(total));
            });
        if (!s.rigBackup.empty())
            button(panel, "Recuperar copia", [this] {
                rigChange("Recuperar rig", [&] {
                    Rig old;
                    if (old.read(s.rigBackup)) {
                        s.rigBackup = s.rig.json();
                        s.rig = old;
                        bone = 0;
                        joints.clear();
                    }
                });
            });
    }
    if (rigMode != 1) {
        auto toolsRow = row(panel);
        for (int i : {int(Move), int(Rotate), int(Scale)}) {
            if (scope == 3 && i != Move)
                continue;
            auto b = button(toolsRow, QStringList{"", "Mover", "Rotar", "Escala"}[i], [this, i] {
                drawing = false;
                setTool(i);
                requestPanel();
            });
            b->setCheckable(true);
            b->setChecked(tool == i);
            b->setIcon(glyph(i));
        }
        if (!scope)
            option(panel, "Simetría", rigSymmetry);
    }
    if (rigMode == 0 && !scope) {
        auto line = row(panel);
        button(line, drawing ? "Cancelar dibujo" : "Dibujar hueso", [this] {
            drawing = !drawing;
            setTool(Joint);
            requestPanel();
            rigHint();
        });
        button(line, "Extender", [this] { rigAdd(true); })->setEnabled(canBone());
    }
    if (rigMode == 0 && scope) {
        auto line = row(panel);
        button(line, "Origen en la cadera", [this] {
            rigChange("Origen", [&] {
                int k = s.rig.index("Cadera");
                s.rig.pivot = k < 0 ? V() : s.rig.bones.at(k).a;
            });
        });
        button(line, "Listo", [this] {
            scope = 0;
            setTool(Joint);
            requestPanel();
        });
        label(panel, "Origen   ·   X / Y / Z");
        line = row(panel);
        for (int j = 0; j < 3; j++)
            number(line, r.pivot[j], -1000, 1000, [this, j](float x) { s.rig.pivot[j] = x; });
        if (scope == 2)
            button(panel, "Restablecer posición del personaje",
                   [this] { rigChange("Restablecer personaje", [&] { s.rig.root = M(); }); });
    }
    if (hasBone() && !scope) {
        auto b = r.bones.at(bone);
        auto name = new QLineEdit(b.name);
        panel->addWidget(name);
        name->setReadOnly(rigMode != 0 || b.locked);
        name->setToolTip("Nombre del hueso · usa I y D para identificar parejas");
        connect(name, &QLineEdit::editingFinished, name, [this, name, id = b.id] {
            QString next = name->text().trimmed();
            if (!canBone() || s.rig.bones.at(bone).id != id || next.isEmpty() ||
                s.rig.index(next) >= 0) {
                requestPanel();
                return;
            }
            rigChange("Renombrar hueso", [&] { s.rig.bones[bone].name = next; });
        });
        if (b.locked)
            label(panel, "Hueso bloqueado. Desbloquéalo en el explorador.");
        if (rigMode == 0 && !b.locked) {
            auto line = row(panel);
            for (int k : {0, 1}) {
                auto btn = button(line, k ? "Punta" : "Inicio", [this, k] {
                    endpoint = k;
                    setTool(Move);
                    requestPanel();
                });
                btn->setCheckable(true);
                btn->setChecked(endpoint == k);
            }
            line = row(panel);
            line->addWidget(new QLabel("Longitud"));
            number(line, (b.b - b.a).length(), .001, 1000, [this](float x) {
                auto a = s.rig.bones.at(bone);
                V dir = (a.b - a.a).normalized();
                s.rig.joint(bone, true, a.a + (dir.isNull() ? V(0, 1, 0) : dir) * x, rigSymmetry);
            });
            QStringList parents = {"Sin padre"};
            QList<int> ids = {-1};
            for (int i = 0; i < r.bones.size(); i++)
                if (!r.descends(i, bone)) {
                    parents << r.bones.at(i).name;
                    ids << i;
                }
            line = row(panel);
            line->addWidget(new QLabel("Padre"));
            selectBox(line, parents, ids.indexOf(b.parent), [this, ids](int k) {
                rigChange("Cambiar padre", [&] {
                    auto &r = s.rig;
                    r.connectTo(bone, ids[k], false);
                    if (rigSymmetry && r.opposite(bone) >= 0)
                        r.connectTo(r.opposite(bone),
                                    r.opposite(ids[k]) < 0 ? ids[k] : r.opposite(ids[k]), false);
                });
            });
            if (b.parent >= 0)
                button(panel, b.joined ? "Separar articulación" : "Unir a la punta del padre", [this] {
                    rigChange("Conectar articulación", [&] {
                        auto &r = s.rig;
                        auto b = r.bones.at(bone);
                        r.connectTo(bone, b.parent, !b.joined);
                        if (rigSymmetry && r.opposite(bone) >= 0)
                            r.mirror(bone);
                    });
                });
            line = row(panel);
            button(line, "Duplicar", [this] {
                rigChange("Duplicar hueso", [&] {
                    auto b = s.rig.bones.at(bone);
                    V d(.13, 0, 0);
                    bone = s.rig.add(b.name, b.a + d, b.b + d, b.parent, false, b.controller);
                });
            });
            button(line, "Reflejar",
                   [this] { rigChange("Reflejar hueso", [&] { bone = s.rig.mirror(bone); }); });
            button(line, "Dividir",
                   [this] { rigChange("Dividir hueso", [&] { bone = s.rig.split(bone); }); });
            if (advanced)
                button(panel, "Reflejar rama completa", [this] {
                    rigChange("Reflejar rama", [&] {
                        auto &r = s.rig;
                        QList<int> branch{bone};
                        int n = r.bones.size();
                        for (int j = 0; j < branch.size(); j++)
                            for (int i = 0; i < n; i++)
                                if (r.bones.at(i).parent == branch.at(j))
                                    branch.append(i);
                        for (int i : branch)
                            if (!r.bones.at(i).locked)
                                r.mirror(i);
                    });
                });
            auto precise = section(panel, "Posición exacta", folded);
            for (int k : {0, 1}) {
                label(precise, k ? "Punta   ·   X / Y / Z" : "Inicio   ·   X / Y / Z");
                auto h = row(precise);
                for (int j = 0; j < 3; ++j)
                    number(h, (k ? b.b : b.a)[j], -1000, 1000, [this, k, j](float x) {
                        auto b = s.rig.bones.at(bone);
                        auto p = k ? b.b : b.a;
                        p[j] = x;
                        s.rig.joint(bone, k, p, rigSymmetry);
                    });
            }
            button(precise, "Restablecer dirección vertical", [this] {
                rigChange("Enderezar hueso", [&] {
                    auto b = s.rig.bones.at(bone);
                    s.rig.joint(bone, true, b.a + V(0, (b.b - b.a).length(), 0), rigSymmetry);
                });
            });
        }
        if (rigMode == 1) {
            label(panel, binding ? "Selecciona piezas en el modelo o en la lista y confirma."
                                 : "Las piezas vinculadas aparecen en turquesa. También puedes "
                                   "arrastrarlas sobre un hueso.");
            auto confirm =
                button(panel,
                       binding ? "Confirmar selección (" + QString::number(pendingLinks.size()) + ")"
                               : "Vincular pieza",
                       [this] {
                           if (binding)
                               bindPieces(bone, pendingLinks);
                           else {
                               binding = true;
                               weightPaint = false;
                               requestPanel();
                               rigHint();
                               updateViews();
                           }
                       });
            confirm->setEnabled(canBone() && (!binding || !pendingLinks.isEmpty()));
            auto list = new QListWidget;
            list->setFixedHeight(172);
            panel->addWidget(list);
            list->setSelectionMode(QAbstractItemView::ExtendedSelection);
            list->setDragEnabled(true);
            list->setDefaultDropAction(Qt::CopyAction);
            for (int i = 0; i < s.parts.size(); i++) {
                auto &part = s.parts.at(i);
                if (part.group)
                    continue;
                bool linked = r.links.value(part.uid.toString()) == b.id;
                auto item = new QListWidgetItem((linked ? "✓  " : "    ") + part.name, list);
                if (linked)
                    item->setForeground(QColor("#77d9c9"));
                item->setData(Qt::UserRole, i);
                item->setSelected(pendingLinks.contains(i));
            }
            connect(list, &QListWidget::itemSelectionChanged, list, [this, list, confirm] {
                pendingLinks.clear();
                for (auto it : list->selectedItems())
                    pendingLinks.insert(it->data(Qt::UserRole).toInt());
                if (binding) {
                    confirm->setText("Confirmar selección (" + QString::number(pendingLinks.size()) +
                                     ")");
                    confirm->setEnabled(canBone() && !pendingLinks.empty());
                }
                model->update();
            });
            auto actions = row(panel);
            button(actions, "Desvincular", [this] { bindPieces(bone, pendingLinks, true); });
            button(actions, "Cancelar", [this] {
                model->abort();
                updateViews();
            });
            if (advanced && !s.parts.empty()) {
                auto weights = section(panel, "Pesos de la malla", folded);
                QStringList parts;
                for (auto &p : s.parts)
                    parts << p.name;
                skinPart = qBound(0, skinPart, int(parts.size() - 1));
                selectBox(weights, parts, skinPart, [this](int k) {
                    skinPart = k;
                    requestPanel();
                    updateViews();
                });
                auto id = s.parts.at(skinPart).uid.toString();
                if (!s.parts.at(skinPart).locked && canBone()) {
                    button(weights, "Asignar pesos automáticos", [this, id] {
                        rigChange("Pesos automáticos",
                                  [&] { s.rig.autoSkin(id, s.bindPoints(skinPart)); });
                    });
                    option(weights, "Pintar pesos", weightPaint, [this] { binding = false; });
                    label(weights, "Azul · 0   Verde · 50   Rojo · 100");
                    slider(weights, "Peso", brushWeight, 0, 100);
                    slider(weights, "Radio", weightRadius, 2, 100);
                    auto line = row(weights);
                    button(line, "Suavizar", [this, id] {
                        rigChange("Suavizar pesos",
                                  [&] { s.rig.smooth(id, s.parts.at(skinPart).mesh.indices); });
                    });
                    button(line, "Normalizar", [this, id] {
                        rigChange("Normalizar pesos", [&] {
                            for (auto &w : s.rig.skins[id])
                                Rig::normalize(w);
                        });
                    });
                    line = row(weights);
                    button(line, "Copiar", [this, id] {
                        weightBuffer = s.rig.skins.value(id);
                        hint("Pesos copiados");
                    });
                    button(line, "Pegar", [this, id] {
                        if (weightBuffer.size() != s.parts.at(skinPart).mesh.vertices.size()) {
                            hint("Las mallas deben tener el mismo número de vértices.");
                            return;
                        }
                        rigChange("Pegar pesos", [&] { s.rig.skins[id] = weightBuffer; });
                    });
                    button(line, "Reflejar", [this, id] {
                        rigChange("Reflejar pesos",
                                  [&] { s.rig.mirrorSkin(id, s.bindPoints(skinPart)); });
                    });
                    button(weights, "Quitar influencia de este hueso", [this, id] {
                        rigChange("Quitar influencia", [&] {
                            for (auto &w : s.rig.skins[id]) {
                                w.remove(s.rig.bones.at(bone).id);
                                Rig::normalize(w);
                            }
                        });
                    });
                }
            }
        }
        if (rigMode == 2) {
            selectBox(panel, {"Controlar cada hueso", "Arrastrar extremidad completa"}, tool == IK,
                      [this](int i) {
                          setTool(i ? IK : Joint);
                          requestPanel();
                      });
            button(panel, "◆  Guardar pose en este cuadro", [this] {
                rigKeys(false, true);
            })->setObjectName("primary");
            button(panel, "Fijar solo la selección", [this] { rigKeys(false, false); });
            auto line = row(panel);
            button(line, "Restablecer hueso", [this] { rigPose(0); });
            button(line, "Toda la pose", [this] { rigPose(1); }, "Restablecer toda la pose");
            line = row(panel);
            button(line, "Copiar", [this] { rigPose(2); });
            button(line, "Pegar", [this] { rigPose(3); });
            button(line, "Reflejar", [this] { rigPose(4); });
            if (canBone()) {
                auto precision = section(panel, "Pose exacta", folded);
                auto value = b.sample(s.clip, frame);
                for (int k : {0, 1, 2}) {
                    if (k == 0 && b.joined)
                        continue;
                    label(precision, QStringList{"Desplazamiento", "Giro en grados", "Escala"}[k] +
                                         "   ·   X / Y / Z");
                    auto h = row(precision);
                    for (int j = 0; j < 3; j++)
                        number(h,
                               (k == 0   ? value.pos
                                : k == 1 ? value.rot
                                         : value.size)[j],
                               k == 2 ? .01 : -360, k == 2 ? 100 : 360,
                               [this, k, j, id = b.id](float x) {
                                   if (!canBone() || s.rig.bones.at(bone).id != id)
                                       return;
                                   auto &b = s.rig.bones[bone];
                                   auto t = b.sample(s.clip, frame);
                                   (k == 0 ? t.pos : k == 1 ? t.rot : t.size)[j] = x;
                                   b.put(s.clip, frame, t.data(), autoKey);
                               });
                }
            }
            button(panel, "Guardar en biblioteca…", [this] { rigPose(5); });
            auto options = section(panel, "Límites de movimiento", folded);
            for (int k : {0, 1}) {
                auto h = row(options);
                h->addWidget(new QLabel(k ? "Huesos en cadena" : "Giro máximo"));
                auto spin = new QSpinBox;
                spin->setRange(k ? 1 : 0, k ? 12 : 180);
                spin->setValue(k ? b.chain : b.limit);
                spin->setKeyboardTracking(false);
                if (!k)
                    spin->setSuffix("°");
                h->addWidget(spin);
                connect(spin, &QSpinBox::valueChanged, spin, [this, k](int x) {
                    if (canBone())
                        rigChange("Límite articular", [&] {
                            auto &b = s.rig.bones[bone];
                            (k ? b.chain : b.limit) = x;
                        });
                });
            }
            button(options, b.controller ? "Quitar controlador" : "Añadir controlador", [this] {
                if (canBone())
                    rigChange("Controlador", [&] {
                        auto &b = s.rig.bones[bone];
                        b.controller = !b.controller;
                    });
            });
        }
    }
    if (rigMode == 0) {
        auto build = section(panel, "Crear esqueleto", folded);
        auto templates =
            selectBox(build,
                      {"Castor original", "Personaje humanoide", "Animal bípedo", "Animal cuadrúpedo",
                       "Caricatura", "Animal con cola", "Ave", "Criatura personalizada"},
                      s.parts.size() > 3 && s.parts.at(0).name == "Cuerpo" ? 0 : 1, [](int) {});
        button(build, "Generar y ajustar al modelo",
               [this, templates] { rigTemplate(templates->currentIndex()); });
        button(build, "Crear esqueleto guiado", [this] {
            stop();
            begin("Esqueleto guiado");
            guide = 0;
            guideSide = false;
            landmarks.clear();
            drawing = false;
            s.angle = 0;
            s.pitch = 0;
            scope = 0;
            layoutMode->setCurrentIndex(0);
            sync();
            rigHint();
        });
        if (!r.bones.empty())
            label(build, "El rig actual se guarda como copia al generar otro.");
    }
    if (rigMode == 2 && QStringList{"Walk", "Idle", "Swim", "Jump", "Run"}.contains(s.clip))
        label(
            panel,
            "La acción original también mueve las piezas. Usa ＋ Animación para empezar desde reposo.");
    auto display = section(panel, "Vista del esqueleto", folded);
    option(display, "Ver huesos a través del modelo", through);
    slider(display, "Opacidad", modelOpacity, 0, 100);
    selectBox(display, {"Líneas y articulaciones", "Octaedros", "Cilindros", "Controles de animación"},
              boneStyle, [this](int k) {
                  boneStyle = k;
                  updateViews();
              });
    option(display, "Ejes locales", model->local);
    option(display, "Ajustar a 15° y 0,1", model->snap);
}
