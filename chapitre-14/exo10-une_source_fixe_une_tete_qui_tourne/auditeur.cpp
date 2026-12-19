// Une source fixe, une tete qui tourne : le banc du chapitre.
//  1. A chaque image on pose la position ET l'orientation de l'auditeur (avant + haut), avec le decalage de monde
//     du chapitre 17 ajoute a la position.
//  2. Une source immobile a 1,50 m sur la droite ; la tete fait un tour complet par pas de 45 degres ; on releve
//     les deux gains (gauche, droite) en milliemes dans panoramique.txt.
//  3. Un mur s'interpose : occlusion a TROIS rayons (centre et deux bords de la source) -> occlusion.txt.
//  4. avant.png : la scene vue de dessus, avec le mur.
//
// Honnetete : les gains sortent de MON modele (panoramique a puissance egale + attenuation en 1/distance avec
// plancher), pas d'une mesure du moteur audio du kit. Le moteur est appele de la meme facon (position, avant, haut)
// ; voir l'appel en commentaire dans PoserAuditeur().
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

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


// ---------- vecteurs ----------
struct V3 { float x, y, z; };
static V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static float Len(V3 a) { return std::sqrt(Dot(a, a)); }
static V3 Norm(V3 a) { const float l = Len(a); return l > 1e-6f ? a * (1.f / l) : V3{0.f, 0.f, 0.f}; }

static const float kPi = 3.14159265358979f;

// ---------- l'auditeur : position, AVANT et HAUT ----------
struct Auditeur {
    V3 position;
    V3 avant;
    V3 haut;
};

// La tete tourne autour de l'axe vertical : lacet positif = vers la gauche (convention OpenXR : avant = -Z, Y en haut).
static V3 AvantDepuisLacet(float lacetDeg) {
    const float a = lacetDeg * kPi / 180.f;
    return {-std::sin(a), 0.f, -std::cos(a)};
}

// Pose l'auditeur pour cette image. Le decalage de monde (locomotion du chapitre 17) s'ajoute a la position de la
// tete ; l'orientation (avant ET haut) est posee a chaque image, sinon le son ne suit pas la tete.
// Dans le moteur : audio.SetListenerPosition(p.x, p.y, p.z);
//                  audio.SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);
static Auditeur PoserAuditeur(V3 positionTete, float lacetDeg, V3 decalageMonde) {
    Auditeur a;
    a.position = positionTete + decalageMonde;
    a.avant = AvantDepuisLacet(lacetDeg);
    a.haut = {0.f, 1.f, 0.f};
    return a;
}

// ---------- gains gauche / droite ----------
static const float kDistanceMin = 1.0f;  // plancher d'attenuation : en dessous d'un metre, le gain ne grimpe plus

struct Gains { float gauche, droite; };

static Gains CalculerGains(const Auditeur &a, V3 source) {
    const V3 versSource = source - a.position;
    const float d = Len(versSource);
    const V3 droite = Norm(Cross(a.avant, a.haut));  // la droite de l'auditeur
    const float pan = d > 1e-6f ? Dot(Norm(versSource), droite) : 0.f;  // -1 : tout a gauche, +1 : tout a droite
    const float gainDistance = kDistanceMin / std::max(d, kDistanceMin);
    const float angle = (pan + 1.f) * kPi / 4.f;  // puissance egale : gauche^2 + droite^2 = constante
    return {gainDistance * std::cos(angle), gainDistance * std::sin(angle)};
}
static int Millieme(float g) { return int(std::lround(g * 1000.f)); }

// ---------- occlusion a trois rayons ----------
// Le mur est une plaque verticale dans le plan x = xMur, large de 2*demi dans la direction Z, centree en zCentre.
struct Mur { float x, zCentre, demi; };
static bool Bloque(const Mur &m, V3 de, V3 vers) {
    if ((de.x - m.x) * (vers.x - m.x) > 0.f) return false;  // le mur n'est pas entre les deux points
    const float t = (m.x - de.x) / (vers.x - de.x);
    const float z = de.z + (vers.z - de.z) * t;
    return std::fabs(z - m.zCentre) <= m.demi;
}
static const float kRayonSource = 0.30f;  // les rayons visent le centre et les deux bords de la source

struct Occlusion { int bloques; int occlusion; int volume; };  // occlusion et volume en milliemes
static Occlusion Occluer(const Mur &m, const Auditeur &a, V3 source) {
    const V3 cibles[3] = {source, source + V3{0.f, 0.f, -kRayonSource}, source + V3{0.f, 0.f, kRayonSource}};
    int bloques = 0;
    for (const V3 &c : cibles) if (Bloque(m, a.position, c)) ++bloques;
    const int occ = bloques * 1000 / 3;  // 0, 333, 666 ou 1000 : trois rayons donnent quatre paliers
    return {bloques, occ, 1000 - occ};
}

// ---------- avant.png : la scene vue de dessus ----------
static void DessinerScene(const char *nom, const Auditeur &a, V3 source, const Mur &m) {
    Image im(640, 480);
    im.Rect(0, 0, 639, 479, 14, 17, 26);
    const float echelle = 150.f;  // pixels par metre
    auto px = [&](V3 p, float &x, float &y) { x = 160.f + p.x * echelle; y = 260.f + p.z * echelle; };
    float x, y, x2, y2;
    px({0.f, 0.f, 0.f}, x, y);
    for (int i = -1; i <= 3; ++i) im.Ligne(160.f + i * echelle, 60.f, 160.f + i * echelle, 440.f, 0, 40, 44, 54);
    // le mur
    px({m.x, 0.f, m.zCentre - m.demi}, x, y); px({m.x, 0.f, m.zCentre + m.demi}, x2, y2);
    im.Ligne(x, y, x2, y2, 4, 230, 150, 60);
    // les trois rayons
    const V3 cibles[3] = {source, source + V3{0.f, 0.f, -kRayonSource}, source + V3{0.f, 0.f, kRayonSource}};
    for (const V3 &c : cibles) {
        px(a.position, x, y); px(c, x2, y2);
        const bool b = Bloque(m, a.position, c);
        im.Ligne(x, y, x2, y2, 0, b ? 220 : 80, b ? 80 : 220, b ? 80 : 120);
    }
    // l'auditeur (disque + fleche de l'avant), la source (carre)
    px(a.position, x, y);
    im.Disque(int(x), int(y), 9, 90, 170, 240);
    px(a.position + a.avant * 0.4f, x2, y2);
    im.Ligne(x, y, x2, y2, 1, 90, 170, 240);
    px(source, x, y);
    im.Rect(int(x) - 7, int(y) - 7, int(x) + 7, int(y) + 7, 250, 220, 80);
    Texte(im, 10, 10, "VUE DE DESSUS", 3, 255, 255, 255);
    Texte(im, 10, 36, "AUDITEUR BLEU  SOURCE JAUNE  MUR ORANGE", 2, 200, 200, 210);
    Texte(im, 10, 56, "ROUGE : RAYON BLOQUE  VERT : RAYON LIBRE", 2, 200, 200, 210);
    EcrirePng(im, nom);
}

int main() {
    InitCrc();
    const V3 teteMonde = {0.f, 1.60f, 0.f};
    const V3 aucunDecalage = {0.f, 0.f, 0.f};
    const V3 source = {1.5f, 1.60f, 0.f};  // immobile, a 1,50 m sur la droite de l'auditeur qui regarde -Z

    // 1. Le panoramique : huit lacets.
    FILE *fp = std::fopen("panoramique.txt", "w");
    if (!fp) return 1;
    for (int lacet = 0; lacet < 360; lacet += 45) {
        const Auditeur a = PoserAuditeur(teteMonde, float(lacet), aucunDecalage);
        const Gains g = CalculerGains(a, source);
        std::fprintf(fp, "lacet : %d, gauche : %d, droite : %d\n", lacet, Millieme(g.gauche), Millieme(g.droite));
    }
    std::fclose(fp);

    // 2. L'occlusion : le mur glisse devant la source, sept positions ; la tete regarde droit devant (lacet 0).
    const Auditeur regardDroit = PoserAuditeur(teteMonde, 0.f, aucunDecalage);
    const float centres[7] = {-0.5f, -0.3f, -0.1f, 0.0f, 0.1f, 0.3f, 0.5f};
    FILE *fo = std::fopen("occlusion.txt", "w");
    if (!fo) return 1;
    Mur dernier = {0.75f, 0.f, 0.2f};
    for (int i = 0; i < 7; ++i) {
        const Mur m = {0.75f, centres[i], 0.2f};
        const Occlusion o = Occluer(m, regardDroit, source);
        std::fprintf(fo, "position : %d, bloques : %d, occlusion : %d, volume : %d\n", i + 1, o.bloques, o.occlusion, o.volume);
        if (i == 3) dernier = m;
    }
    std::fclose(fo);

    // 3. La capture : le mur centre, les trois rayons bloques.
    DessinerScene("avant.png", regardDroit, source, dernier);

    // 4. Controle a l'ecran : le decalage de monde est bien ajoute a la position de l'auditeur.
    const Auditeur decale = PoserAuditeur(teteMonde, 0.f, V3{-1.5f, 0.f, 0.f});
    const Gains g0 = CalculerGains(regardDroit, source), g1 = CalculerGains(decale, source);
    std::printf("sans decalage : gauche %d, droite %d ; decalage (-1,5 ; 0 ; 0) : gauche %d, droite %d (source a 3 m)\n",
                Millieme(g0.gauche), Millieme(g0.droite), Millieme(g1.gauche), Millieme(g1.droite));
    return 0;
}
