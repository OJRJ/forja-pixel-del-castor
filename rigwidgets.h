#pragma once
struct RigTree : QTreeWidget {
    std::function<void(int, QSet<int>)> drop;
    void dragEnterEvent(QDragEnterEvent *ev) override {
        if (ev->source() == this || qobject_cast<QListWidget *>(ev->source()))
            ev->acceptProposedAction();
    }
    void dragMoveEvent(QDragMoveEvent *ev) override { ev->acceptProposedAction(); }
    void dropEvent(QDropEvent *ev) override {
        auto target = itemAt(ev->position().toPoint());
        int i = target ? target->data(0, Qt::UserRole).toInt() : -1;
        QSet<int> ids;
        if (auto source = qobject_cast<QListWidget *>(ev->source()))
            for (auto item : source->selectedItems())
                ids.insert(item->data(Qt::UserRole).toInt());
        ev->ignore();
        QTimer::singleShot(0, this, [this, i, ids] { drop(i, ids); });
    }
};
static QIcon boneIcon(QString color) {
    QByteArray svg =
        QString(
            R"svg(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="40" height="40"><g fill="none" stroke="%1" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><circle cx="5" cy="19" r="3"/><circle cx="19" cy="5" r="3"/><path d="M5 16L8 9L16 5M8 19L15 16L19 8M8 9L15 16"/></g></svg>)svg")
            .arg(color)
            .toUtf8();
    QPixmap p;
    p.loadFromData(svg, "SVG");
    return QIcon(p);
}
