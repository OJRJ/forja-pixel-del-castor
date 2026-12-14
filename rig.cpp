#include "engine.h"
using Q = QQuaternion;
static Pose unpack(A a) {
    if (a.size() != 3)
        return {{}, {}, {1, 1, 1}};
    return {v(a.at(0)), v(a.at(1)), v(a.at(2))};
}
Pose Bone::sample(QString clip, int f) const {
    auto draft = drafts.value(clip).toObject().value(QString::number(f)).toArray();
    if (!draft.empty())
        return unpack(draft);
    auto row = keys.value(clip).toObject();
    int lo = -1, hi = INT_MAX;
    for (auto k : row.keys()) {
        int n = k.toInt();
        if (n <= f)
            lo = qMax(lo, n);
        if (n >= f)
            hi = qMin(hi, n);
    }
    if (lo < 0)
        lo = hi;
    if (hi == INT_MAX)
        hi = lo;
    Pose a = unpack(row.value(QString::number(lo)).toArray());
    if (lo == hi)
        return a;
    Pose b = unpack(row.value(QString::number(hi)).toArray());
    float u = float(f - lo) / (hi - lo);
    return {a.pos + (b.pos - a.pos) * u,
            Q::slerp(Q::fromEulerAngles(a.rot), Q::fromEulerAngles(b.rot), u).toEulerAngles(),
            a.size + (b.size - a.size) * u};
}
void Bone::put(QString clip, int f, A a, bool key) {
    if (locked)
        return;
    auto write = [&](J &map, A value) {
        J row = map.value(clip).toObject();
        auto k = QString::number(f);
        if (value.empty())
            row.remove(k);
        else
            row[k] = value;
        if (row.empty())
            map.remove(clip);
        else
            map[clip] = row;
    };
    if (!a.empty()) {
        auto t = unpack(a);
        auto q = Q::fromEulerAngles(t.rot).normalized();
        if (q.scalar() < 0)
            q = -q;
        float angle = qRadiansToDegrees(2 * acos(qBound(-1.f, q.scalar(), 1.f)));
        if (angle > limit + .001f)
            t.rot = Q::fromAxisAndAngle(q.vector().normalized(), limit).toEulerAngles();
        for (int j = 0; j < 3; ++j)
            t.size[j] = qBound(.01f, t.size[j], 100.f);
        if (joined)
            t.pos = {};
        a = t.data();
    }
    write(drafts, key ? A{} : a);
    if (key)
        write(keys, a);
}
int Rig::index(QString name) const {
    for (int i = 0; i < bones.size(); ++i)
        if (bones[i].name == name)
            return i;
    return -1;
}
int Rig::byId(QString id) const {
    for (int i = 0; i < bones.size(); ++i)
        if (bones[i].id == id)
            return i;
    return -1;
}
static QString other(QString name) {
    if (name.endsWith(" I"))
        return name.chopped(2) + " D";
    if (name.endsWith(" D"))
        return name.chopped(2) + " I";
    return {};
}
int Rig::opposite(int i) const { return valid(i) ? index(other(bones[i].name)) : -1; }
bool Rig::descends(int i, int p) const {
    for (int n = 0; valid(i) && n <= bones.size(); ++n, i = bones[i].parent)
        if (i == p)
            return true;
    return false;
}
int Rig::add(QString name, V a, V b, int parent, bool joined, bool control) {
    if (!valid(parent))
        parent = -1;
    joined = joined && parent >= 0;
    if (joined)
        a = bones.at(parent).b;
    if (name.isEmpty())
        name = "Hueso " + QString::number(bones.size() + 1);
    QString base = name;
    for (int n = 2; index(name) >= 0; ++n)
        name = base + " " + QString::number(n);
    bones.append(Bone{name, a, b, parent, joined});
    bones.last().controller = control;
    return bones.size() - 1;
}
void Rig::connectTo(int i, int parent, bool join) {
    if (!valid(i) || bones.at(i).locked || descends(parent, i))
        return;
    auto &b = bones[i];
    b.parent = valid(parent) ? parent : -1;
    b.joined = join && b.parent >= 0;
    if (b.joined)
        b.a = bones.at(parent).b;
}
void Rig::remove(int i) {
    if (!valid(i) || bones.at(i).locked)
        return;
    auto old = bones.takeAt(i);
    for (auto &b : bones) {
        if (b.parent == i) {
            b.parent = old.parent;
            b.joined = false;
        }
        if (b.parent > i)
            --b.parent;
    }
    links.removeIf([&](auto it) { return it.value() == old.id; });
    for (auto &mesh : skins)
        for (auto &w : mesh) {
            w.remove(old.id);
            normalize(w);
        }
}
int Rig::split(int i) {
    if (!valid(i) || bones.at(i).locked)
        return i;
    Bone old = bones.at(i);
    V mid = (old.a + old.b) / 2;
    bones[i].b = mid;
    int next = add(old.name + " punta", mid, old.b, i, true, old.controller);
    bones[i].controller = false;
    for (int j = 0; j < next; j++)
        if (bones.at(j).parent == i && bones.at(j).joined)
            bones[j].parent = next;
    return next;
}
int Rig::mirror(int i) {
    if (!valid(i))
        return -1;
    Bone b = bones.at(i);
    int p = opposite(b.parent);
    if (p < 0)
        p = b.parent;
    QString name = other(b.name);
    if (name.isEmpty()) {
        bones[i].name += b.b.x() < plane ? " I" : " D";
        name = other(bones.at(i).name);
    }
    int j = index(name);
    if (j < 0)
        j = add(name, reflect(b.a), reflect(b.b), p, false, b.controller);
    if (bones.at(j).locked || j == i || descends(p, j))
        return j;
    connectTo(j, p, b.joined && p >= 0 && (reflect(b.a) - bones.at(p).b).length() < .001);
    joint(j, false, reflect(b.a), false);
    joint(j, true, reflect(b.b), false);
    return j;
}
void Rig::joint(int i, bool tip, V p, bool symmetry) {
    if (!valid(i) || bones.at(i).locked)
        return;
    int mate = opposite(i);
    if (!tip && bones.at(i).joined) {
        joint(bones.at(i).parent, true, p, symmetry);
        return;
    }
    if (tip) {
        for (auto &b : std::as_const(bones))
            if (b.parent == i && b.joined && b.locked)
                return;
        bones[i].b = p;
        for (auto &b : bones)
            if (b.parent == i && b.joined)
                b.a = p;
    } else
        bones[i].a = p;
    if (symmetry && mate >= 0)
        joint(mate, tip, reflect(p), false);
}
void Rig::transform(const M &m) {
    for (auto &b : bones) {
        b.a = m.map(b.a);
        b.b = m.map(b.b);
    }
    pivot = m.map(pivot);
}
QList<M> Rig::deltas(QString clip, int f) const {
    QList<M> result(bones.size());
    QList<bool> done(bones.size(), false);
    for (int i = 0; i < bones.size(); ++i) {
        QList<int> path;
        for (int j = i; valid(j) && !done[j]; j = bones[j].parent) {
            path << j;
            done[j] = true;
        }
        while (!path.empty()) {
            int j = path.takeLast();
            auto &b = bones[j];
            auto t = b.sample(clip, f);
            M m = valid(b.parent) ? result.at(b.parent) : M();
            if (t.pos != V() || t.rot != V() || t.size != V(1, 1, 1)) {
                m.translate(b.a + (b.joined ? V() : t.pos));
                m.rotate(Q::fromEulerAngles(t.rot));
                m.scale(t.size);
                m.translate(-b.a);
            }
            result[j] = m;
        }
    }
    return result;
}
void Rig::solve(int i, V target, QString clip, int f, bool key) {
    if (!valid(i) || bones.at(i).locked)
        return;
    for (int step = 0; step < 14; ++step) {
        int j = i;
        for (int d = 0; valid(j) && d < bones.at(i).chain; d++, j = bones.at(j).parent) {
            if (bones.at(j).locked)
                continue;
            auto mats = deltas(clip, f);
            auto &b = bones[j];
            V pivot = mats.at(j).map(b.a), end = mats.at(i).map(bones.at(i).b);
            if ((target - end).length() < .001)
                return;
            M inv = valid(b.parent) ? mats.at(b.parent).inverted() : M();
            V a = inv.mapVector(end - pivot), z = inv.mapVector(target - pivot);
            if (a.length() < .0001 || z.length() < .0001)
                continue;
            auto t = b.sample(clip, f);
            t.rot = (Q::rotationTo(a, z) * Q::fromEulerAngles(t.rot)).toEulerAngles();
            b.put(clip, f, t.data(), key);
        }
    }
}
J Rig::snapshot(QString clip, int f) const {
    J result;
    for (auto &b : bones)
        result[b.id] = b.sample(clip, f).data();
    return result;
}
void Rig::paste(J values, QString clip, int f, bool key, bool flip) {
    for (int i = 0; i < bones.size(); ++i) {
        int j = flip ? opposite(i) : -1;
        A a = values.value(bones.at(j < 0 ? i : j).id).toArray();
        if (a.empty())
            continue;
        auto t = unpack(a);
        if (flip) {
            t.pos[0] *= -1;
            t.rot[1] *= -1;
            t.rot[2] *= -1;
        }
        bones[i].put(clip, f, t.data(), key);
    }
}
int Rig::transfer(const Rig &source) {
    // Keep local rotation offsets and rescale free translations by bone length.
    int total = 0;
    QMap<QString, QString> names;
    for (auto &b : bones) {
        int i = source.index(b.name);
        if (i < 0 || b.locked)
            continue;
        auto &prev = source.bones.at(i);
        names[prev.id] = b.id;
        float ratio = (b.b - b.a).length() / qMax(.001f, (prev.b - prev.a).length());
        auto apply = [&](J map, bool key) {
            for (auto clip : map.keys()) {
                auto track = map.value(clip).toObject();
                for (auto f : track.keys()) {
                    auto t = unpack(track.value(f).toArray());
                    t.pos *= ratio;
                    b.put(clip, f.toInt(), t.data(), key);
                    total++;
                }
            }
        };
        apply(prev.keys, true);
        apply(prev.drafts, false);
    }
    for (auto name : source.library.keys()) {
        auto pose = source.library.value(name).toObject();
        auto target = library.value(name).toObject();
        for (auto id : pose.keys())
            if (names.contains(id))
                target[names.value(id)] = pose.value(id);
        if (!target.empty())
            library[name] = target;
    }
    return total;
}
bool Rig::animated() const {
    for (auto &b : bones)
        if (!b.keys.empty() || !b.drafts.empty())
            return true;
    return false;
}
J Rig::json() const {
    A list, matrix;
    for (auto &b : bones)
        list.append(J{{"id", b.id},
                      {"name", b.name},
                      {"a", vec(b.a)},
                      {"b", vec(b.b)},
                      {"parent", b.parent},
                      {"joined", b.joined},
                      {"locked", b.locked},
                      {"visible", b.visible},
                      {"controller", b.controller},
                      {"limit", b.limit},
                      {"chain", b.chain},
                      {"keys", b.keys},
                      {"drafts", b.drafts}});
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            matrix.append(root(i, j));
    J bindings, weights;
    for (auto it = links.cbegin(); it != links.cend(); ++it)
        bindings[it.key()] = it.value();
    for (auto it = skins.cbegin(); it != skins.cend(); ++it) {
        A mesh;
        for (auto &w : it.value()) {
            J point;
            for (auto k = w.cbegin(); k != w.cend(); ++k)
                point[k.key()] = k.value();
            mesh.append(point);
        }
        weights[it.key()] = mesh;
    }
    return {{"bones", list},  {"links", bindings}, {"skins", weights}, {"pivot", vec(pivot)},
            {"plane", plane}, {"root", matrix},    {"poses", library}};
}
bool Rig::read(J data) {
    *this = {};
    if (data.empty())
        return true;
    A matrix = data["root"].toArray();
    if (matrix.size() != 16)
        return false;
    for (int i = 0; i < 16; i++)
        root(i / 4, i % 4) = matrix.at(i).toDouble();
    root.optimize();
    bool ok;
    root.inverted(&ok);
    if (!ok)
        return false;
    pivot = v(data["pivot"]);
    plane = data["plane"].toDouble();
    library = data["poses"].toObject();
    for (auto entry : data["bones"].toArray()) {
        J o = entry.toObject();
        Bone b;
        b.id = o["id"].toString();
        b.name = o["name"].toString();
        if (b.id.isEmpty() || byId(b.id) >= 0 || bones.size() >= 4096)
            return false;
        b.a = v(o["a"]);
        b.b = v(o["b"]);
        b.parent = o["parent"].toInt(-1);
        b.joined = o["joined"].toBool();
        b.locked = o["locked"].toBool();
        b.visible = o["visible"].toBool(true);
        b.controller = o["controller"].toBool();
        b.limit = qBound(0, o["limit"].toInt(180), 180);
        b.chain = qBound(1, o["chain"].toInt(2), 12);
        b.keys = o["keys"].toObject();
        b.drafts = o["drafts"].toObject();
        bones << b;
    }
    for (int i = 0; i < bones.size(); ++i) {
        auto &b = bones[i];
        if (b.parent < -1 || b.parent >= bones.size() || descends(b.parent, i) ||
            (b.joined && b.parent < 0))
            return false;
        if (b.joined)
            b.a = bones.at(b.parent).b;
    }
    auto bind = data["links"].toObject();
    for (auto k : bind.keys())
        if (byId(bind[k].toString()) >= 0)
            links[k] = bind[k].toString();
    auto weights = data["skins"].toObject();
    for (auto k : weights.keys())
        for (auto value : weights[k].toArray()) {
            J j = value.toObject();
            Influence w;
            for (auto id : j.keys())
                if (byId(id) >= 0)
                    w[id] = qBound(0., j[id].toDouble(), 1.);
            normalize(w);
            skins[k].append(w);
        }
    return true;
}
void Rig::normalize(Influence &w) {
    w.removeIf([](auto it) { return it.value() <= .00001f; });
    float sum = 0;
    for (float x : w)
        sum += x;
    if (sum > 0)
        for (float &x : w)
            x /= sum;
}
void Rig::assign(Influence &w, QString id, float value) {
    w.remove(id);
    normalize(w);
    for (auto &x : w)
        x *= 1 - value;
    if (value > 0)
        w[id] = value;
    normalize(w);
}
float Rig::distance(V p, V a, V b) {
    V d = b - a;
    return (p - a - d * qBound(0.f, V::dotProduct(p - a, d) / qMax(.000001f, d.lengthSquared()), 1.f))
        .length();
}
void Rig::autoSkin(QString id, const QList<V> &points) {
    Skin mesh;
    for (auto p : points) {
        QList<QPair<float, QString>> hits;
        for (auto &b : bones)
            hits.append({distance(p, b.a, b.b), b.id});
        std::sort(hits.begin(), hits.end());
        Influence w;
        for (auto h : hits.mid(0, 4))
            w[h.second] = 1 / (.0001f + h.first * h.first);
        normalize(w);
        mesh.append(w);
    }
    skins[id] = mesh;
    links.remove(id);
}
void Rig::smooth(QString id, const QList<int> &indices) {
    Skin old = skins.value(id), next = old;
    for (int k = 0; k + 2 < indices.size(); k += 3)
        for (int j = 0; j < 3; j++) {
            int a = indices[k + j], b = indices[k + (j + 1) % 3];
            if (a >= old.size() || b >= old.size())
                return;
            for (auto it = old.at(b).cbegin(); it != old.at(b).cend(); ++it)
                next[a][it.key()] += it.value();
        }
    for (auto &w : next)
        normalize(w);
    skins[id] = next;
}
void Rig::mirrorSkin(QString id, const QList<V> &points) {
    Skin old = skins.value(id);
    if (old.size() != points.size())
        return;
    // Balanced nearest-neighbour search for asymmetric meshes.
    QList<int> order;
    for (int i = 0; i < points.size(); i++)
        order << i;
    std::function<void(int, int, int)> build = [&](int l, int h, int d) {
        if (l >= h)
            return;
        int m = (l + h) / 2;
        std::nth_element(order.begin() + l, order.begin() + m, order.begin() + h,
                         [&](int a, int b) { return points[a][d] < points[b][d]; });
        build(l, m, (d + 1) % 3);
        build(m + 1, h, (d + 1) % 3);
    };
    build(0, order.size(), 0);
    for (int i = 0; i < points.size(); i++) {
        V target = reflect(points[i]);
        float best = 1e30;
        int pick = i;
        std::function<void(int, int, int)> find = [&](int l, int h, int d) {
            if (l >= h)
                return;
            int m = (l + h) / 2, k = order.at(m);
            auto delta = points[k] - target;
            if (delta.lengthSquared() < best) {
                best = delta.lengthSquared();
                pick = k;
            }
            int n = (d + 1) % 3;
            bool left = delta[d] > 0;
            find(left ? l : m + 1, left ? m : h, n);
            if (delta[d] * delta[d] < best)
                find(left ? m + 1 : l, left ? h : m, n);
        };
        find(0, order.size(), 0);
        Influence w;
        for (auto it = old.at(pick).cbegin(); it != old.at(pick).cend(); ++it) {
            int j = opposite(byId(it.key()));
            w[j < 0 ? it.key() : bones.at(j).id] += it.value();
        }
        skins[id][i] = w;
    }
}
QList<V> Scene::bindPoints(int i) const {
    if (i < 0 || i >= parts.size())
        return {};
    M m;
    for (int j = i; j >= 0; j = parts[j].parent) {
        auto &p = parts[j];
        m = Pose{p.pos, p.rot, p.size}.matrix() * m;
    }
    m.scale(parts[i].size);
    auto points = parts[i].mesh.vertices;
    for (auto &p : points)
        p = m.map(p);
    return points;
}
void Scene::generateRig(int type) {
    auto root = rig.root;
    rig = {};
    rig.root = root;
    V low(1e9, 1e9, 1e9), high = -low;
    for (int i = 0; i < parts.size(); i++)
        for (auto p : bindPoints(i))
            for (int k = 0; k < 3; k++) {
                low[k] = qMin(low[k], p[k]);
                high[k] = qMax(high[k], p[k]);
            }
    if (low.y() > high.y()) {
        low = V(-1, -1, -1);
        high = -low;
    }
    V mid = (high + low) / 2, span = (high - low) / 2;
    if (type == 0) {
        mid = {};
        span = {1, 1, 1};
    }
    for (int i = 0; i < 3; i++)
        if (span[i] < .01)
            span[i] = .1;
    auto pt = [&](float x, float y, float z) { return mid + span * V(x, y, z); };
    rig.plane = mid.x();
    bool beaver = type == 0, quad = type == 3, bird = type == 6;
    float hip = beaver ? -.78f : quad ? 0.f : type == 2 ? -.32f : -.12f;
    float chest = beaver ? .02f : quad ? .1f : type == 4 ? .15f : .44f;
    float neck = beaver ? .21f : type == 4 ? .25f : .61f;
    float back = quad ? -.54f : 0, front = quad ? .51f : 0;
    auto chain = [&](QString name, int parent, V tip, bool control = false) {
        return rig.add(name, rig.bones.at(parent).b, tip, parent, true, control);
    };
    int base = rig.add("Raíz", pt(0, hip - .17, back), pt(0, hip, back));
    rig.pivot = rig.bones.at(base).b;
    if (type == 7)
        return;
    int pelvis = chain("Cadera", base, pt(0, hip + .13, back), true);
    rig.bones[pelvis].chain = 1;
    int spine = chain("Columna", pelvis, pt(0, (hip + chest) / 2, 0));
    int torso = chain("Pecho", spine, pt(0, chest, front));
    int throat = chain("Cuello", torso, pt(0, neck, quad ? .68 : .05));
    int head = chain("Cabeza", throat, pt(0, beaver ? 1.24 : .91, quad ? .86 : .11), true);
    for (int i : {-1, 1}) {
        float x = i;
        QString side = i < 0 ? " I" : " D";
        if (beaver)
            rig.add("Oreja" + side, pt(x * .55, 1.05, .04), pt(x * .74, 1.38, .04), head, false);
        float w = beaver ? .71f : quad ? .45f : type == 2 ? .66f : .48f;
        int shoulder = chain("Hombro" + side, torso, pt(x * w, chest, front + (beaver ? .25 : 0)));
        int arm = chain((bird ? "Ala" : "Brazo") + side, shoulder,
                        pt(x * (bird     ? .71
                                : beaver ? .71
                                : quad   ? .46
                                         : .66),
                           bird     ? .49
                           : beaver ? -.31
                           : quad   ? -.41
                                    : .15,
                           quad     ? .45
                           : beaver ? .25
                                    : 0));
        int fore = chain("Antebrazo" + side, arm,
                         pt(x * (bird     ? .88
                                 : beaver ? .71
                                 : quad   ? .46
                                          : .78),
                            bird     ? .39
                            : beaver ? -.55
                            : quad   ? -.8
                                     : -.09,
                            quad     ? .55
                            : beaver ? .34
                                     : .06));
        int hand = chain("Mano" + side, fore,
                         pt(x * (bird     ? .98
                                 : beaver ? .71
                                 : quad   ? .46
                                          : .84),
                            bird     ? .31
                            : beaver ? -.73
                            : quad   ? -.93
                                     : -.22,
                            quad     ? .7
                            : beaver ? .43
                                     : .09),
                         true);
        rig.bones[hand].chain = 3;
        int leg = chain("Pierna" + side, pelvis, pt(x * .41, beaver ? -.86 : -.49, back + .12));
        int shin = chain("Rodilla" + side, leg, pt(x * .43, beaver ? -1.09 : -.86, back));
        int foot = chain("Pie" + side, shin,
                         pt(x * .43, beaver ? -1.13 : -.94, back + (beaver ? .49 : .28)), true);
        rig.bones[foot].chain = 3;
    }
    if (beaver || type == 5 || quad || bird) {
        int tail = rig.add("Base de cola", pt(0, hip, back - .08),
                           pt(0, hip - .06,
                              beaver ? -.44
                              : quad ? -.7
                                     : -.33),
                           pelvis, false);
        int body = chain("Cola", tail, pt(0, beaver ? -1.02 : hip - .04, beaver ? -1.15 : -.83));
        int end =
            chain("Punta de cola", body, pt(0, beaver ? -1.26 : hip + .16, beaver ? -1.89 : -.98), true);
        rig.bones[end].chain = 3;
    }
    if (beaver) {
        for (int i = 0; i < parts.size(); ++i) {
            auto &p = parts[i];
            auto id = p.uid.toString();
            int j = rig.index(p.name == "Cuerpo" ? "Columna" : p.name);
            if (j < 0 && p.parent >= 0) {
                auto owner = rig.links.value(parts[p.parent].uid.toString());
                if (!owner.isEmpty())
                    rig.links[id] = owner;
            }
            if (j >= 0)
                rig.links[id] = rig.bones.at(j).id;
            if (p.name == "Cola" || p.name.startsWith("Brazo ")) {
                int a = rig.index("Base de cola"), b = rig.index("Cola"), c = rig.index("Punta de cola");
                if (p.name != "Cola") {
                    a = j;
                    b = rig.index("Antebrazo" + p.name.right(2));
                    c = b;
                }
                if (a < 0 || b < 0 || c < 0)
                    continue;
                Skin mesh;
                for (V point : bindPoints(i)) {
                    float d = p.name == "Cola" ? (-point.z() - .44f) / .71f : (-point.y() - .31f) / .2f;
                    float t = qBound(0.f, d + .5f, 1.f), u = qBound(0.f, d - .5f, 1.f);
                    Influence w;
                    w[rig.bones.at(a).id] += 1 - t;
                    w[rig.bones.at(b).id] += t - u;
                    w[rig.bones.at(c).id] += u;
                    Rig::normalize(w);
                    mesh.append(w);
                }
                rig.skins[id] = mesh;
            }
        }
    }
}
void Scene::guided(const QMap<int, V> &points) {
    auto root = rig.root;
    rig = {};
    rig.root = root;
    rig.pivot = points.value(0, points.first());
    rig.plane = rig.pivot.x();
    const int parents[] = {-1, 0, 1, 2, 1, 4, 5, 1, 7, 8, 0, 10, 0, 12, 0, 14};
    QStringList names = {"Raíz",     "Columna",       "Cuello",       "Cabeza",
                         "Hombro I", "Brazo I",       "Antebrazo I",  "Hombro D",
                         "Brazo D",  "Antebrazo D",   "Pierna I",     "Pierna baja I",
                         "Pierna D", "Pierna baja D", "Base de cola", "Cola"};
    QMap<int, int> ids;
    for (int k : points.keys()) {
        int p = parents[k];
        while (p >= 0 && !ids.contains(p))
            p = parents[p];
        auto tip = points.value(k);
        int i = rig.add(names[k], p < 0 ? tip - V(0, .2, 0) : points.value(p), tip, ids.value(p, -1),
                        true, k == 3 || k == 6 || k == 9 || k == 11 || k == 13 || k == 15);
        ids[k] = i;
        if (k == 6 || k == 9 || k == 11 || k == 13) {
            rig.bones[i].controller = false;
            QString name = (k == 6 || k == 9 ? QString("Mano") : QString("Pie")) +
                           (k == 6 || k == 11 ? " I" : " D");
            int j =
                rig.add(name, tip, tip + (tip - rig.bones.at(i).a).normalized() * .14f, i, true, true);
            rig.bones[j].chain = 3;
        }
    }
}
