// Transient workspace choices live outside the saved rig.
int bone = 0, rigMode = 0, scope = 0, endpoint = 0, boneStyle = 0, modelOpacity = 55, guide = -1,
    skinPart = 0, brushWeight = 100, weightRadius = 24;
bool through = true, rigSymmetry = false, drawing = false, binding = false, weightPaint = false,
     guideSide = false;
QSet<int> joints, pendingLinks;
QMap<int, V> landmarks;
J poseBuffer;
Skin weightBuffer;
std::function<void()> rigPanel;
std::function<void(int)> chooseBone;
QStringList steps = {"Cadera",
                     "Pecho",
                     "Cuello",
                     "Cabeza",
                     "Hombro izquierdo",
                     "Codo izquierdo",
                     "Mano izquierda",
                     "Hombro derecho",
                     "Codo derecho",
                     "Mano derecha",
                     "Rodilla izquierda",
                     "Pie izquierdo",
                     "Rodilla derecha",
                     "Pie derecho",
                     "Inicio de cola",
                     "Punta de cola"};
bool rigging() const { return workspace == 5; }
bool hasBone() const { return s.rig.valid(bone); }
bool canBone() const { return hasBone() && !s.rig.bones.at(bone).locked; }
void rigKey(int i, int f, A a) {
    if (s.rig.valid(i))
        s.rig.bones[i].put(s.clip, f, a);
}
void rigKeys(bool remove, bool all) {
    begin(remove ? "Quitar clave del rig" : "Fijar pose");
    QSet<int> ids;
    for (int joint : joints)
        ids.insert(joint / 2);
    ids.insert(bone);
    for (int i = 0; i < s.rig.bones.size(); i++)
        if (all || ids.contains(i))
            rigKey(i, frame, remove ? A{} : s.rig.bones.at(i).sample(s.clip, frame).data());
    finish();
    refresh();
}
void bindPieces(int i, QSet<int> pieces, bool remove = false) {
    if (!s.rig.valid(i) || s.rig.bones.at(i).locked)
        return;
    begin(remove ? "Desvincular piezas" : "Vincular piezas");
    for (int index : pieces) {
        if (index < 0 || index >= s.parts.size() || s.parts.at(index).locked || s.parts.at(index).group)
            continue;
        auto id = s.parts.at(index).uid.toString();
        if (remove) {
            if (s.rig.links.value(id) != s.rig.bones.at(i).id)
                continue;
            s.rig.links.remove(id);
        } else
            s.rig.links[id] = s.rig.bones.at(i).id;
        s.rig.skins.remove(id);
    }
    pendingLinks.clear();
    binding = false;
    finish();
    refresh();
}
void rigHint() {
    if (!hint)
        return;
    QString msg =
        guide >= 0 ? QString("Paso %1/16   ·   %2   ·   %3")
                         .arg(guide + 1)
                         .arg(steps.value(guide))
                         .arg(guideSide ? "Ajusta la profundidad de lado" : "Marca el punto de frente")
        : drawing        ? "Arrastra para dibujar. Empieza en una punta para extenderla."
        : weightPaint    ? "Pinta sobre los vértices. Mayús elimina influencia."
        : rigMode == 1   ? (binding ? "Selecciona las piezas y pulsa Confirmar."
                                    : "Elige un hueso y pulsa Vincular pieza.")
        : scope == 1     ? "Ajusta solo el esqueleto. La geometría permanece en su sitio."
        : scope == 2     ? "Mueve el personaje con su esqueleto."
        : scope == 3     ? "Arrastra el origen de giro y escala."
        : tool == IK     ? "Arrastra la mano, el pie o la cola para mover toda la cadena."
        : tool == Rotate ? "Arrastra un anillo para girar."
        : tool == Scale  ? "Arrastra un eje o el centro para escalar."
        : rigMode == 2   ? "Arrastra una punta para girar el hueso."
                         : "Arrastra un círculo para moverlo. Mayús añade articulaciones.";
    hint(msg + "    ·    Esc cancela    ·    ⌘Z deshace");
}
void guideNext() {
    guideSide = false;
    s.angle = 0;
    s.pitch = 0;
    if (++guide >= steps.size()) {
        guide = -1;
        if (!landmarks.empty()) {
            if (!s.rig.bones.empty())
                s.rigBackup = s.rig.json();
            s.guided(landmarks);
            bone = 0;
        }
        if (original) {
            s.angle = original->scene.angle;
            s.pitch = original->scene.pitch;
        }
        landmarks.clear();
        finish();
    }
    refresh();
    rigHint();
}
