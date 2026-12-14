void Studio::layersPanel(QVBoxLayout *panel) {
    if (!valid() || part().group) {
        label(panel, "Selecciona una pieza en la escena.");
        return;
    }
    auto &t = part().texture;
    auto b = section(panel, QString("Capas · %1").arg(part().name), folded);
    if (!editable()) {
        label(b, "Pieza bloqueada");
        return;
    }
    auto actions = row(b);
    button(actions, "Nueva", [this] {
        record("Añadir capa");
        auto &t = part().texture;
        t.add("Capa " + QString::number(t.layers.size() + 1));
        sync();
    });
    button(actions, "Sombras", [this] {
        record("Capa de sombras");
        auto &t = part().texture;
        t.add("Sombras");
        t.layers.last().blend = 1;
        sync();
    });
    if (!t.layers.empty()) {
        auto list = new QListWidget;
        list->setFixedHeight(qBound(46, int(t.layers.size() * 26 + 8), 114));
        b->addWidget(list);
        for (int i = t.layers.size() - 1; i >= 0; i--) {
            const auto &l = t.layers.at(i);
            auto item = new QListWidgetItem((l.locked ? "[Fija] " : "") + l.name, list);
            item->setCheckState(l.visible ? Qt::Checked : Qt::Unchecked);
            item->setData(Qt::UserRole, i);
            item->setFlags(item->flags() | Qt::ItemIsEditable);
        }
        list->setCurrentRow(t.layers.size() - 1 - t.active);
        connect(list, &QListWidget::currentRowChanged, this, [this, list](int r) {
            if (r < 0)
                return;
            part().texture.active = list->item(r)->data(Qt::UserRole).toInt();
            QTimer::singleShot(0, this, [this] { requestPanel(); });
        });
        connect(list, &QListWidget::itemChanged, this, [this](QListWidgetItem *item) {
            record("Editar capa");
            auto &l = part().texture.layers[item->data(Qt::UserRole).toInt()];
            l.visible = item->checkState() == Qt::Checked;
            l.name = item->text().remove("[Fija] ");
            updateViews();
        });
        auto combo = new QComboBox;
        combo->addItems(PaintLayer::modes());
        combo->setCurrentIndex(t.layers[t.active].blend);
        b->addWidget(combo);
        connect(combo, &QComboBox::activated, this, [this](int i) {
            record("Fusión");
            auto &t = part().texture;
            t.layers[t.active].blend = i;
            updateViews();
        });
        auto h = row(b);
        h->addWidget(new QLabel("Opacidad"));
        auto spin = new QSpinBox;
        spin->setRange(0, 100);
        spin->setSuffix(" %");
        spin->setValue(t.layers[t.active].opacity);
        h->addWidget(spin);
        connect(spin, &QSpinBox::valueChanged, this, [this](int i) {
            record("Opacidad");
            auto &t = part().texture;
            t.layers[t.active].opacity = i;
            updateViews();
        });
        auto more = new QPushButton("Opciones de capa");
        auto menu = new QMenu(more);
        more->setMenu(menu);
        b->addWidget(more);
        auto action = [&](QString name, auto fn) {
            menu->addAction(name, [this, name, fn] {
                record(name);
                auto &t = part().texture;
                fn(t, t.active);
                sync();
            });
        };
        menu->addAction("Renombrar…", [this] {
            auto &t = part().texture;
            auto name =
                QInputDialog::getText(this, "Capa", "Nombre", QLineEdit::Normal, t.layers[t.active].name)
                    .trimmed();
            if (name.isEmpty())
                return;
            record("Renombrar capa");
            auto &current = part().texture;
            current.layers[current.active].name = name;
            sync();
        });
        menu->addAction("Combinar capas visibles", [this] {
            auto &tex = part().texture;
            for (auto &l : std::as_const(tex.layers))
                if (l.locked || !l.visible) {
                    hint("Muestra y desbloquea todas las capas antes de combinarlas.");
                    return;
                }
            auto image = tex.flatten(part().color);
            record("Combinar capas");
            auto &t = part().texture;
            t.layers.clear();
            t.add("Combinada");
            t.layers.first().image = image;
            sync();
        });
        action("Subir", [](Texture &t, int i) {
            if (i + 1 < t.layers.size())
                t.layers.swapItemsAt(i, ++t.active);
        });
        action("Bajar", [](Texture &t, int i) {
            if (i)
                t.layers.swapItemsAt(i, --t.active);
        });
        action("Duplicar", [](Texture &t, int i) {
            auto copy = t.layers[i];
            copy.name += " copia";
            t.layers.insert(++t.active, copy);
        });
        action("Bloquear / desbloquear",
               [](Texture &t, int i) { t.layers[i].locked = !t.layers[i].locked; });
        action("Alternar bloqueo de transparencia",
               [](Texture &t, int i) { t.layers[i].alpha = !t.layers[i].alpha; });
        action("Quitar máscara", [](Texture &t, int i) {
            if (!t.layers[i].locked)
                t.layers[i].mask = QImage();
        });
        action("Eliminar capa", [](Texture &t, int i) {
            if (!t.layers[i].locked) {
                t.layers.removeAt(i);
                t.active = qMax(0, i - 1);
            }
        });
        auto mask = new QCheckBox("Editar máscara");
        mask->setChecked(editMask);
        b->addWidget(mask);
        connect(mask, &QCheckBox::clicked, this, [this](bool on) { editMask = on; });
        mask->setToolTip("El pincel oculta la capa. El borrador vuelve a mostrarla.");
    } else
        label(b, "El primer trazo crea una capa.");
    auto uvBox = section(panel, "Textura · " + QString::number(t.size) + " px", folded);
    auto res = new QComboBox;
    for (int n = 8; n <= 1024; n *= 2)
        res->addItem(QString::number(n), n);
    res->addItem("Personalizar…", 0);
    res->setCurrentIndex(res->findData(t.size));
    uvBox->addWidget(res);
    connect(res, &QComboBox::activated, this, [this, res](int i) {
        auto &t = part().texture;
        int n = res->itemData(i).toInt();
        if (!n) {
            bool ok = false;
            n = QInputDialog::getInt(this, "Textura", "Lado en píxeles", t.size, 8, 1024, 1, &ok);
            if (!ok) {
                requestPanel();
                return;
            }
        }
        if (n < t.size && !t.layers.empty() &&
            QMessageBox::question(this, "Reducir textura", "Pueden perderse detalles. ¿Continuar?") !=
                QMessageBox::Yes) {
            requestPanel();
            return;
        }
        record("Resolución de textura");
        part().texture.resize(n);
        sync();
    });
    auto proj = new QComboBox;
    proj->addItems({"Esférica", "Cilíndrica", "Plana XY", "Cúbica", "Atlas por triángulo"});
    proj->setCurrentIndex(t.projection);
    uvBox->addWidget(proj);
    connect(proj, &QComboBox::activated, this, [this](int i) {
        record("Proyección UV");
        part().texture.projection = i;
        updateViews();
    });
    button(uvBox, "Exportar textura PNG…", [this] {
        auto file = QFileDialog::getSaveFileName(this, "Textura", part().name + ".png", "PNG (*.png)");
        if (!file.isEmpty() && !part().texture.flatten(part().color).save(file, "PNG"))
            QMessageBox::warning(this, "Textura", "No se pudo guardar");
    });
}
