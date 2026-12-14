#pragma once
#include "engine.h"
#include <QtWidgets>

enum Tool { Pick, Move, Rotate, Scale, Vertex, Edge, Face, Joint, IK, Pen, Erase, Restore };
struct Editor {
    Scene s;
    bool playing = false;
    std::function<void()> paintedView;
#include "paint.inc"
    bool surface = true;
    int radius = 12, opacity = 100;
    QColor brush = "#fff9e7";
    int selected = 0, frame = 0, ink = 0, workspace = 0;
    Tool tool = Pick;
    bool bones = false, onion = false, autoKey = true, advanced = false, dirty = false;
    QUndoStack stack;
#include "rigeditor.inc"
    struct State {
        Scene scene;
        int frame, selected, bone;
        QSet<int> selection;
    };
    struct Edit : QUndoCommand {
        Editor &owner;
        State before, after;
        QUuid object;
        bool first = true;
        Edit(Editor &e, State a, State b, QString name)
            : QUndoCommand(name), owner(e), before(std::move(a)), after(std::move(b)) {
            if (before.selected >= 0 && before.selected < before.scene.parts.size())
                object = before.scene.parts.at(before.selected).uid;
        }
        void undo() override { owner.restore(before); }
        void redo() override {
            if (first)
                first = false;
            else
                owner.restore(after);
        }
    };
    std::optional<State> original;
    QString operation;
    bool dragging = false;
    Editor() { stack.setUndoLimit(120); }
    State snapshot() const { return {s, frame, selected, bone, selection}; }
    void restore(const State &a) {
        stop();
        s = a.scene;
        selected = a.selected;
        bone = a.bone;
        joints.clear();
        pendingLinks.clear();
        selection = a.selection;
        frame = a.frame;
        refresh();
    }
    void finish() {
        dragging = false;
        if (!original)
            return;
        auto old = std::move(*original);
        original.reset();
        const auto &a = old.scene;
        if (a == s)
            return;
        QString name = operation;
        if (name.isEmpty()) {
            name = "Editar propiedades";
            if (s.parts.size() > a.parts.size())
                name = "Añadir " + s.parts.constLast().name;
            else if (s.parts.size() < a.parts.size())
                name = "Eliminar " + a.parts.value(old.selected).name;
            else if (a.palette != s.palette)
                name = "Editar paleta";
            else if (a.clip != s.clip)
                name = "Animación " + s.clip;
            else if (a.style() != s.style())
                name = "Ajustar imagen";
            else
                for (int i = 0; i < s.parts.size(); i++) {
                    auto &x = a.parts.at(i);
                    auto &y = s.parts.at(i);
                    if (x == y)
                        continue;
                    name = (x.color != y.color     ? "Cambiar material · "
                            : x.keys != y.keys     ? "Editar claves · "
                            : x.parent != y.parent ? "Jerarquía · "
                                                   : "Editar · ") +
                           y.name;
                    break;
                }
        }
        stack.push(new Edit(*this, std::move(old), snapshot(), name));
        dirty = true;
    }
    void begin(QString name) {
        finish();
        original = snapshot();
        operation = name;
        dragging = true;
    }
    void cancel() {
        if (!original)
            return;
        auto old = std::move(*original);
        original.reset();
        dragging = false;
        restore(old);
    }
    void resetHistory() {
        original.reset();
        dragging = false;
        stack.clear();
    }
    QSet<int> selection;
    std::function<void()> updateViews, refresh, stop;
    std::function<void(int)> select;
    std::function<void(QString)> hint;
    bool valid() const { return selected >= 0 && selected < s.parts.size(); }
    bool editable() const { return valid() && !s.parts[selected].locked; }
    Part &part() { return s.parts[selected]; }
    void record(QString name = {}) {
        begin(name);
        dragging = false;
        QTimer::singleShot(0, &stack, [this] {
            if (!dragging)
                finish();
        });
    }
    void history(bool back) {
        finish();
        if (back)
            stack.undo();
        else
            stack.redo();
        dirty = !stack.isClean();
    }
    void key(int i, int f, A values) {
        auto &p = s.parts[i];
        if (p.locked)
            return;
        auto keys = p.keys.value(s.clip).toObject();
        if (values.isEmpty())
            keys.remove(QString::number(f));
        else
            keys[QString::number(f)] = values;
        if (keys.empty())
            p.keys.remove(s.clip);
        else
            p.keys[s.clip] = keys;
    }
    void transform(int i, Pose value) {
        auto &p = s.parts[i];
        if (p.locked)
            return;
        auto keys = p.keys.value(s.clip).toObject();
        if ((workspace == 2 && autoKey) || keys.contains(QString::number(frame))) {
            key(i, frame, value.data());
            return;
        }
        auto old = s.pose(i, frame);
        if (!keys.isEmpty()) {
            // Outside recording, transform the full track by the same offset.
            for (auto name : keys.keys()) {
                auto a = keys[name].toArray();
                keys[name] = Pose{v(a.at(0)) + value.pos - old.pos, v(a.at(1)) + value.rot - old.rot,
                                  v(a.at(2)) + value.size - old.size}
                                 .data();
            }
            p.keys[s.clip] = keys;
        } else {
            p.pos += value.pos - old.pos;
            p.rot += value.rot - old.rot;
            p.size += value.size - old.size;
        }
    }
    void switchClip(QString name, int duration = 0) {
        stop();
        record();
        s.clips[s.clip] = A{s.frames, s.fps};
        s.clip = name;
        auto saved = s.clips.value(name).toArray();
        s.frames = duration ? duration : qBound(1, saved.at(0).toInt(8), 120);
        s.fps = qBound(1, saved.at(1).toInt(10), 60);
        s.clips[name] = A{s.frames, s.fps};
        frame = 0;
        refresh();
    }
    // Keep parents before children so old projects and the renderer use the same indices.
    bool reparent(QSet<int> moving, int target) {
        if (moving.isEmpty())
            return false;
        for (int i = target; i >= 0; i = s.parts[i].parent)
            if (moving.contains(i))
                return false;
        for (int i : moving)
            if (s.parts[i].locked)
                return false;
        auto world = s.matrices(frame);
        M inv = target < 0 ? M() : world[target].inverted();
        for (int i : moving) {
            auto &p = s.parts[i];
            M adjust = inv * (p.parent < 0 ? M() : world[p.parent]);
            auto rotate = QQuaternion::fromRotationMatrix(adjust.normalMatrix());
            auto convert = [&](Pose t) {
                return Pose{adjust.map(t.pos),
                            (rotate * QQuaternion::fromEulerAngles(t.rot)).toEulerAngles(), t.size};
            };
            auto base = convert({p.pos, p.rot, p.size});
            p.pos = base.pos;
            p.rot = base.rot;
            for (auto clip : p.keys.keys()) {
                J keys = p.keys[clip].toObject();
                for (auto k : keys.keys()) {
                    auto a = keys[k].toArray();
                    keys[k] = convert({v(a.at(0)), v(a.at(1)), v(a.at(2))}).data();
                }
                p.keys[clip] = keys;
            }
            p.parent = target;
        }
        QList<Part> sorted;
        QMap<int, int> map;
        map[-1] = -1;
        while (sorted.size() < s.parts.size()) {
            for (int i = 0; i < s.parts.size(); i++) {
                if (map.contains(i) || !map.contains(s.parts[i].parent))
                    continue;
                auto p = s.parts[i];
                p.parent = map[p.parent];
                map[i] = sorted.size();
                sorted << p;
            }
        }
        selected = map[selected];
        s.parts = sorted;
        selection.clear();
        return true;
    }
};
