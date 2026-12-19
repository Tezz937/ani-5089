// Le menu qu'on porte au poignet : un menu ancre a la main gauche par COMPOSITION de poses, qui n'apparait
// que si la paume se tourne vers le visage (produit scalaire avec un seuil), et que l'on vise avec la pose de
// VISEE de la main droite (jamais la pose de paume), avec un rayon dessine et un retour haptique au survol.
//
// Le simulateur du kit n'a pas de manettes : ce programme rejoue donc le geste avec des poses de mains
// fabriquees a la main (une paume tournee vers le visage, puis le poignet baisse), calcule tout avec les
// memes formules que dans le casque, et dessine les deux captures lui-meme (ouvert.png et range.png).
// Les appels du kit qu'il remplace sont indiques en commentaire : LocateActionPose(NK_XR_USAGE_GRIP_POSE_LEFT)
// pour la paume, LocateActionPose(NK_XR_USAGE_AIM_POSE) pour la visee, ApplyHaptic(...) pour la vibration.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// ---------- petite algebre : vecteurs, matrices 3x3 en colonnes, poses ----------
struct V3 { float x, y, z; };
static V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static float Len(V3 a) { return std::sqrt(Dot(a, a)); }
static V3 Norm(V3 a) { const float l = Len(a); return l > 1e-6f ? a * (1.f / l) : V3{0.f, 0.f, 0.f}; }

struct M3 { V3 c0, c1, c2; };  // colonnes : axes locaux X, Y, Z exprimes dans le monde
static V3 Tourner(const M3 &m, V3 v) { return m.c0 * v.x + m.c1 * v.y + m.c2 * v.z; }
static M3 Mul(const M3 &a, const M3 &b) { return {Tourner(a, b.c0), Tourner(a, b.c1), Tourner(a, b.c2)}; }

struct Pose { V3 p; M3 r; };
static const M3 kIdentite = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

// Composition de poses : la pose b exprimee dans le repere de a, ramenee dans le monde.
static Pose Composer(const Pose &a, const Pose &b) { return {a.p + Tourner(a.r, b.p), Mul(a.r, b.r)}; }

// Une orientation dont l'axe Y local est la normale donnee (la normale d'une paume).
static M3 OrientationDeNormale(V3 n) {
    V3 ref = std::fabs(n.y) > 0.95f ? V3{0.f, 0.f, -1.f} : V3{0.f, 1.f, 0.f};
    const V3 x = Norm(Cross(ref, n));
    const V3 z = Cross(x, n);
    return {x, n, z};
}
// Une orientation dont l'avant (-Z local) pointe vers la direction donnee (pose de visee).
static M3 OrientationDeVisee(V3 avant) {
    const V3 z = avant * -1.f;
    const V3 x = Norm(Cross(V3{0.f, 1.f, 0.f}, z));
    return {x, Cross(z, x), z};
}

// ---------- ecrivain PNG (deflate non compresse) et dessin ----------
static uint32_t crcTable[256];
static void InitCrc() {
    for (uint32_t n = 0; n < 256; ++n) {
        uint32_t c = n;
        for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crcTable[n] = c;
    }
}
static uint32_t Crc(const uint8_t *d, size_t n) {
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i) c = crcTable[(c ^ d[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}
static void Be32(std::vector<uint8_t> &v, uint32_t x) { for (int s = 24; s >= 0; s -= 8) v.push_back(uint8_t(x >> s)); }
static void Chunk(FILE *f, const char *type, const std::vector<uint8_t> &data) {
    std::vector<uint8_t> b;
    Be32(b, uint32_t(data.size()));
    for (int i = 0; i < 4; ++i) b.push_back(uint8_t(type[i]));
    b.insert(b.end(), data.begin(), data.end());
    Be32(b, Crc(b.data() + 4, b.size() - 4));
    std::fwrite(b.data(), 1, b.size(), f);
}
struct Image {
    int w, h;
    std::vector<uint8_t> px;
    Image(int w_, int h_) : w(w_), h(h_), px(size_t(w_) * h_ * 3, 0) {}
    void Set(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        uint8_t *p = &px[(size_t(y) * w + x) * 3];
        p[0] = r; p[1] = g; p[2] = b;
    }
    void Rect(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) Set(x, y, r, g, b);
    }
    void Disque(int cx, int cy, int R, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = -R; y <= R; ++y) for (int x = -R; x <= R; ++x) if (x * x + y * y <= R * R) Set(cx + x, cy + y, r, g, b);
    }
    void Ligne(float x0, float y0, float x1, float y1, int ep, uint8_t r, uint8_t g, uint8_t b) {
        const int n = int(std::max(std::fabs(x1 - x0), std::fabs(y1 - y0))) + 1;
        for (int i = 0; i <= n; ++i) {
            const float t = float(i) / float(n);
            Disque(int(x0 + (x1 - x0) * t), int(y0 + (y1 - y0) * t), ep, r, g, b);
        }
    }
    // Remplit un polygone convexe (quadrilatere projete).
    void Polygone(const std::vector<std::pair<float, float>> &pts, uint8_t r, uint8_t g, uint8_t b) {
        float ymin = 1e9f, ymax = -1e9f;
        for (auto &p : pts) { ymin = std::min(ymin, p.second); ymax = std::max(ymax, p.second); }
        for (int y = std::max(0, int(ymin)); y <= std::min(h - 1, int(ymax)); ++y) {
            float xa = 1e9f, xb = -1e9f;
            for (size_t i = 0; i < pts.size(); ++i) {
                const auto &p = pts[i];
                const auto &q = pts[(i + 1) % pts.size()];
                if ((p.second <= y && q.second > y) || (q.second <= y && p.second > y)) {
                    const float x = p.first + (y - p.second) / (q.second - p.second) * (q.first - p.first);
                    xa = std::min(xa, x); xb = std::max(xb, x);
                }
            }
            if (xa <= xb) for (int x = std::max(0, int(xa)); x <= std::min(w - 1, int(xb)); ++x) Set(x, y, r, g, b);
        }
    }
};
static bool EcrirePng(const Image &im, const char *nom) {
    FILE *f = std::fopen(nom, "wb");
    if (!f) return false;
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    std::fwrite(sig, 1, 8, f);
    std::vector<uint8_t> ihdr;
    Be32(ihdr, uint32_t(im.w)); Be32(ihdr, uint32_t(im.h));
    ihdr.push_back(8); ihdr.push_back(2); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    Chunk(f, "IHDR", ihdr);
    std::vector<uint8_t> raw;
    for (int y = 0; y < im.h; ++y) {
        raw.push_back(0);
        raw.insert(raw.end(), im.px.begin() + size_t(y) * im.w * 3, im.px.begin() + size_t(y + 1) * im.w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    size_t pos = 0;
    while (pos < raw.size()) {
        const size_t n = std::min<size_t>(65535, raw.size() - pos);
        z.push_back(pos + n >= raw.size() ? 1 : 0);
        z.push_back(uint8_t(n & 0xFF)); z.push_back(uint8_t(n >> 8));
        z.push_back(uint8_t(~n & 0xFF)); z.push_back(uint8_t((~n >> 8) & 0xFF));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
        pos += n;
    }
    Be32(z, (b << 16) | a);
    Chunk(f, "IDAT", z);
    Chunk(f, "IEND", {});
    std::fclose(f);
    return true;
}

// Police 3x5 (majuscules, chiffres, quelques signes).
static const char *Glyphe(char c) {
    static const char *L[26] = {"010101111101101", "110101110101110", "011100100100011", "110101101101110",
        "111100110100111", "111100110100100", "011100101101011", "101101111101101", "111010010010111",
        "001001001101010", "101101110101101", "100100100100111", "101111111101101", "110101101101101",
        "010101101101010", "110101110100100", "010101101111011", "110101110101101", "011100010001110",
        "111010010010010", "101101101101111", "101101101101010", "101111111111101", "101101010101101",
        "101101010010010", "111001010100111"};
    static const char *C[10] = {"111101101101111", "010110010010111", "111001111100111", "111001111001111",
        "101101111001001", "111100111001111", "111100111101111", "111001001001001", "111101111101111", "111101111001111"};
    if (c >= 'A' && c <= 'Z') return L[c - 'A'];
    if (c >= '0' && c <= '9') return C[c - '0'];
    if (c == '.') return "000000000000010";
    if (c == '-') return "000000111000000";
    if (c == ':') return "000010000010000";
    return nullptr;
}
static void Texte(Image &im, int x, int y, const std::string &s, int k, uint8_t r, uint8_t g, uint8_t b) {
    for (char c : s) {
        if (const char *gl = Glyphe(c))
            for (int i = 0; i < 15; ++i)
                if (gl[i] == '1') im.Rect(x + (i % 3) * k, y + (i / 3) * k, x + (i % 3) * k + k - 1, y + (i / 3) * k + k - 1, r, g, b);
        x += 4 * k;
    }
}

// ---------- la scene : la tete, les deux mains, le menu ----------
struct Camera {
    V3 pos;       // la tete, regard vers -Z
    float focale; // pixels
    int cx, cy;
    bool Projeter(V3 p, float &x, float &y) const {
        const V3 l = p - pos;
        if (l.z > -0.05f) return false;
        x = cx + focale * l.x / -l.z;
        y = cy - focale * l.y / -l.z;
        return true;
    }
};

struct Bouton { const char *nom; float z0, z1; };  // bande dans le plan du menu (axe Z local), en metres

static const float kDemiLargeur = 0.09f;  // le menu fait 18 cm de large
static const float kSeuilProduitScalaire = 0.70f;  // 0,70 : la paume doit etre a moins de 45 degres du visage
static const Bouton kBoutons[3] = {{"REPRENDRE", -0.062f, -0.022f}, {"OPTIONS", -0.020f, 0.020f}, {"QUITTER", 0.022f, 0.062f}};

struct Scene {
    V3 tete;      // position de la tete
    V3 regard;    // direction du regard (vecteur avant)
    Pose paumeGauche;  // pose de paume (grip) de la main gauche
    Pose viseeDroite;  // pose de visee (aim) de la main droite
};

static void Vibrer(const char *main, float amplitude, float secondes) {
    // Dans le casque : session->ApplyHaptic(actionVibration, amplitude, secondes);
    std::printf("haptique : main %s, amplitude %.2f, %.0f ms\n", main, amplitude, secondes * 1000.f);
}

// Rend la scene dans une image. 'nom' : fichier PNG. Ecrit aussi les resultats sur la sortie standard.
static void Rendre(const Scene &sc, const char *nom, const char *titre) {
    Image im(640, 480);
    im.Rect(0, 0, 639, 479, 14, 17, 26);
    const Camera cam = {sc.tete, 230.f, 320, 110};
    float x, y, x2, y2;
    // quelques reperes au sol pour situer la scene
    for (int i = -3; i <= 3; ++i) {
        if (cam.Projeter({float(i) * 0.5f, 0.f, -0.1f}, x, y) && cam.Projeter({float(i) * 0.5f, 0.f, -3.f}, x2, y2))
            im.Ligne(x, y, x2, y2, 0, 48, 52, 62);
    }

    // 1. La paume gauche et le menu, par composition : le menu est 10 cm au-dessus de la paume.
    const Pose decalage = {{0.f, 0.10f, 0.f}, kIdentite};
    const Pose menu = Composer(sc.paumeGauche, decalage);
    const V3 normale = Tourner(sc.paumeGauche.r, V3{0.f, 1.f, 0.f});
    const V3 versVisage = Norm(sc.tete - sc.paumeGauche.p);
    // Le produit scalaire entre la normale de la paume et la direction qui va de la paume vers le visage.
    // (Avec le vecteur du regard : normale . (-regard) ; ici le regard fait face a la main, c'est equivalent.)
    const float produit = Dot(normale, Norm(sc.regard * -1.f));
    const float produitVisage = Dot(normale, versVisage);
    const bool visible = produit > kSeuilProduitScalaire;
    std::printf("%s : produit scalaire normale . (-regard) = %.2f, normale . vers-visage = %.2f, seuil %.2f -> menu %s\n",
                titre, produit, produitVisage, kSeuilProduitScalaire, visible ? "VISIBLE" : "RANGE");

    // 2. Le rayon de visee : origine et direction de la POSE DE VISEE de la main droite (avant = -Z local).
    const V3 origine = sc.viseeDroite.p;
    const V3 direction = Norm(Tourner(sc.viseeDroite.r, V3{0.f, 0.f, -1.f}));
    V3 bout = origine + direction * 1.2f;
    int survole = -1;
    if (visible) {
        const V3 axeX = Tourner(menu.r, V3{1.f, 0.f, 0.f}), axeZ = Tourner(menu.r, V3{0.f, 0.f, 1.f});
        const V3 n = Tourner(menu.r, V3{0.f, 1.f, 0.f});
        const float den = Dot(direction, n);
        if (std::fabs(den) > 1e-4f) {
            const float t = Dot(menu.p - origine, n) / den;
            if (t > 0.f) {
                const V3 impact = origine + direction * t;
                const float lx = Dot(impact - menu.p, axeX), lz = Dot(impact - menu.p, axeZ);
                bout = impact;
                if (std::fabs(lx) <= kDemiLargeur)
                    for (int i = 0; i < 3; ++i)
                        if (lz >= kBoutons[i].z0 && lz <= kBoutons[i].z1) survole = i;
            }
        }
    }
    if (survole >= 0) {
        std::printf("%s : le rayon touche le bouton %s\n", titre, kBoutons[survole].nom);
        Vibrer("droite", 0.3f, 0.04f);
    }

    // 3. Dessin du menu (si visible) : fond, trois boutons, texte.
    if (visible) {
        const V3 axeX = Tourner(menu.r, V3{1.f, 0.f, 0.f}), axeZ = Tourner(menu.r, V3{0.f, 0.f, 1.f});
        auto quad = [&](float xa, float xb, float za, float zb, uint8_t r, uint8_t g, uint8_t b) {
            const V3 coins[4] = {menu.p + axeX * xa + axeZ * za, menu.p + axeX * xb + axeZ * za,
                                 menu.p + axeX * xb + axeZ * zb, menu.p + axeX * xa + axeZ * zb};
            std::vector<std::pair<float, float>> pts;
            for (const V3 &c : coins) { if (cam.Projeter(c, x, y)) pts.push_back({x, y}); }
            if (pts.size() == 4) im.Polygone(pts, r, g, b);
        };
        quad(-kDemiLargeur, kDemiLargeur, -0.07f, 0.07f, 30, 36, 54);
        for (int i = 0; i < 3; ++i) {
            const bool actif = (i == survole);
            quad(-0.08f, 0.08f, kBoutons[i].z0, kBoutons[i].z1, actif ? 240 : 70, actif ? 170 : 90, actif ? 50 : 140);
            const V3 centre = menu.p + axeZ * ((kBoutons[i].z0 + kBoutons[i].z1) * 0.5f);
            if (cam.Projeter(centre, x, y)) {
                const std::string nomB = kBoutons[i].nom;
                const int k = 3;
                Texte(im, int(x) - int(nomB.size()) * 2 * k, int(y) - 2 * k - 1, nomB, k, 255, 255, 255);
            }
        }
    }

    // 4. Le rayon, toujours dessine (sans trait visible, personne ne sait ou il pointe).
    if (cam.Projeter(origine, x, y) && cam.Projeter(bout, x2, y2)) im.Ligne(x, y, x2, y2, 1, 80, 220, 120);
    if (cam.Projeter(bout, x2, y2)) im.Disque(int(x2), int(y2), 4, 80, 220, 120);

    // 5. Les mains : un disque pour la paume gauche (et sa normale), un autre pour la main droite.
    if (cam.Projeter(sc.paumeGauche.p, x, y)) {
        im.Disque(int(x), int(y), 7, 230, 120, 90);
        if (cam.Projeter(sc.paumeGauche.p + normale * 0.15f, x2, y2)) im.Ligne(x, y, x2, y2, 0, 230, 120, 90);
    }
    if (cam.Projeter(origine, x, y)) im.Disque(int(x), int(y), 6, 90, 170, 240);
    Texte(im, 10, 10, titre, 3, 255, 255, 255);
    Texte(im, 10, 34, visible ? "MENU VISIBLE" : "MENU RANGE", 2, visible ? 120 : 220, visible ? 230 : 120, 120);
    EcrirePng(im, nom);
}

int main() {
    InitCrc();
    const V3 tete = {0.f, 1.60f, 0.f};
    const V3 regard = {0.f, 0.f, -1.f};

    // Poignet tourne : la paume gauche est devant et a gauche, sa normale regarde le visage.
    Scene ouvert;
    ouvert.tete = tete;
    ouvert.regard = regard;
    {
        const V3 p = {-0.12f, 1.38f, -0.40f};
        const V3 n = Norm(V3{0.f, 0.f, 1.f} * 0.9f + Norm(tete - p) * 0.4f);  // paume tournee vers le visage
        ouvert.paumeGauche = {p, OrientationDeNormale(n)};
        // La main droite vise le centre du bouton OPTIONS du menu (qui flotte 10 cm au-dessus de la paume).
        const Pose menu = Composer(ouvert.paumeGauche, Pose{{0.f, 0.10f, 0.f}, kIdentite});
        const V3 cible = menu.p + Tourner(menu.r, V3{0.f, 0.f, 0.f});
        const V3 o = {0.22f, 1.30f, -0.25f};
        ouvert.viseeDroite = {o, OrientationDeVisee(Norm(cible - o))};
    }

    // Poignet baisse : la paume regarde le sol, le menu est range ; la main droite montre toujours un rayon.
    Scene range = ouvert;
    {
        const V3 p = {-0.20f, 0.95f, -0.15f};
        range.paumeGauche = {p, OrientationDeNormale(Norm(V3{0.1f, -1.f, 0.1f}))};
        range.viseeDroite = {{0.22f, 1.10f, -0.20f}, OrientationDeVisee(Norm(V3{-0.1f, 0.15f, -1.f}))};
    }

    Rendre(ouvert, "ouvert.png", "OUVERT");
    Rendre(range, "range.png", "RANGE");

    // Taille des boutons en angle apparent, a la distance de la main : doivent faire plusieurs degres.
    const float distance = Len(ouvert.paumeGauche.p + V3{0.f, 0.10f, 0.f} - tete);
    const float hauteurBouton = kBoutons[1].z1 - kBoutons[1].z0;
    std::printf("bouton : %.0f mm de haut a %.0f cm -> %.1f degres (cible d'ecran : 0,5 degre ; casque : 1,5 degre au moins)\n",
                hauteurBouton * 1000.f, distance * 100.f, std::atan(hauteurBouton / distance) * 57.29578f);
    return 0;
}
