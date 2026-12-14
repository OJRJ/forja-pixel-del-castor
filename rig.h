#pragma once
// Endpoints live in bind space. A pose is a delta relative to the parent,
// applied about the joint, never baked into the object or its texture.
struct Bone {
    QString name;
    V a, b;
    int parent = -1;
    bool joined = false, locked = false, visible = true, controller = false;
    int limit = 180, chain = 2;
    QString id = QUuid::createUuid().toString();
    J keys, drafts;
    bool operator==(const Bone &) const = default;
    Pose sample(QString clip, int f) const;
    void put(QString clip, int f, A a, bool key = true);
};
using Influence = QMap<QString, float>;
using Skin = QList<Influence>;
struct Rig {
    QList<Bone> bones;
    QMap<QString, QString> links;
    QMap<QString, Skin> skins;
    J library;
    M root;
    V pivot;
    float plane = 0;
    bool operator==(const Rig &) const = default;
    bool valid(int i) const { return i >= 0 && i < bones.size(); }
    int index(QString name) const;
    int byId(QString id) const;
    int opposite(int i) const;
    bool descends(int i, int parent) const;
    V reflect(V x) const {
        x[0] = 2 * plane - x.x();
        return x;
    }
    int add(QString name, V a, V b, int parent = -1, bool joined = true, bool control = false);
    void remove(int i);
    int split(int i);
    int mirror(int i);
    void joint(int i, bool tip, V p, bool symmetry);
    void transform(const M &m);
    void connectTo(int i, int parent, bool join);
    QList<M> deltas(QString clip, int f) const;
    void solve(int i, V target, QString clip, int f, bool key);
    J snapshot(QString clip, int f) const;
    void paste(J values, QString clip, int f, bool key, bool flip = false);
    bool animated() const;
    int transfer(const Rig &source);
    J json() const;
    bool read(J data);
    static void normalize(Influence &w);
    static void assign(Influence &w, QString id, float value);
    static float distance(V point, V a, V b);
    void autoSkin(QString id, const QList<V> &points);
    void smooth(QString id, const QList<int> &indices);
    void mirrorSkin(QString id, const QList<V> &points);
};
