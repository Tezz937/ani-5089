// Locomotion au manche par decalage de monde : on n'ecrit JAMAIS dans la pose.
// Le programme rejoue deux fois le meme geste (regarder ses pieds, pousser le manche
// vers l'avant pendant 90 images a 72 Hz) : d'abord avec la direction du regard
// employee telle quelle (version fautive), puis avec l'aplatissement.
// Il ecrit regard-bas.png et corrige.png : vue de cote, hauteur de la tete (cercles)
// et d'une main (carres) par rapport au sol.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

struct Vec3 {
    float x, y, z;
};
static Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }

struct Pose {  // ce que le suivi lit : la verite, jamais modifiee
    Vec3 tete;
    Vec3 regard;  // direction du regard, longueur 1
    Vec3 main;
};

// Pas de temps borne : une pause ou un decrochage ne doit pas teleporter.
static float bornerPas(float dt) {
    if (dt < 0.f || dt > 0.25f) return 1.f / 36.f;
    return dt;
}

// Decalage de monde de cette image. 'aplatir' = false : version naturelle (fautive).
static Vec3 pas(const Pose& pose, float manche, bool aplatir, float dt) {
    Vec3 avant = pose.regard;
    if (aplatir) {
        avant.y = 0.f;  // aplatissement : on projette le regard au sol
        const float longueur = std::sqrt(avant.x * avant.x + avant.z * avant.z);
        if (longueur <= 1e-4f) {
            return {0.f, 0.f, 0.f};  // garde-fou : regard vertical, deplacement inoperant
        }
        avant = avant * (1.f / longueur);  // renormalisation : longueur un
    }
    return avant * (manche * 2.5f * bornerPas(dt));
}

// ---------- petit ecrivain PNG (deflate non compresse) ----------
static uint32_t crcTable[256];
static void initCrc() {
    for (uint32_t n = 0; n < 256; ++n) {
        uint32_t c = n;
        for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crcTable[n] = c;
    }
}
static uint32_t crc(const uint8_t* d, size_t n, uint32_t c = 0xFFFFFFFFu) {
    for (size_t i = 0; i < n; ++i) c = crcTable[(c ^ d[i]) & 0xFF] ^ (c >> 8);
    return c;
}
static void be32(std::vector<uint8_t>& v, uint32_t x) {
    for (int s = 24; s >= 0; s -= 8) v.push_back(uint8_t(x >> s));
}
static void chunk(FILE* f, const char* type, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> b;
    be32(b, uint32_t(data.size()));
    for (int i = 0; i < 4; ++i) b.push_back(uint8_t(type[i]));
    b.insert(b.end(), data.begin(), data.end());
    const uint32_t c = crc(b.data() + 4, b.size() - 4) ^ 0xFFFFFFFFu;
    be32(b, c);
    std::fwrite(b.data(), 1, b.size(), f);
}
struct Image {
    int w, h;
    std::vector<uint8_t> px;  // RGB
    Image(int w_, int h_) : w(w_), h(h_), px(size_t(w_) * h_ * 3, 255) {}
    void set(int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        uint8_t* p = &px[(size_t(y) * w + x) * 3];
        p[0] = r; p[1] = g; p[2] = b;
    }
    void rect(int x0, int y0, int x1, int y1, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) set(x, y, r, g, b);
    }
    void disque(int cx, int cy, int R, uint8_t r, uint8_t g, uint8_t b) {
        for (int y = -R; y <= R; ++y)
            for (int x = -R; x <= R; ++x)
                if (x * x + y * y <= R * R) set(cx + x, cy + y, r, g, b);
    }
};
static bool ecrirePng(const Image& im, const char* nom) {
    FILE* f = std::fopen(nom, "wb");
    if (!f) return false;
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    std::fwrite(sig, 1, 8, f);
    std::vector<uint8_t> ihdr;
    be32(ihdr, uint32_t(im.w)); be32(ihdr, uint32_t(im.h));
    ihdr.push_back(8); ihdr.push_back(2); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    chunk(f, "IHDR", ihdr);
    std::vector<uint8_t> raw;
    for (int y = 0; y < im.h; ++y) {
        raw.push_back(0);
        raw.insert(raw.end(), im.px.begin() + size_t(y) * im.w * 3, im.px.begin() + size_t(y + 1) * im.w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    size_t pos = 0;
    uint32_t a = 1, b = 0;
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    while (pos < raw.size() || raw.empty()) {
        const size_t n = std::min<size_t>(65535, raw.size() - pos);
        z.push_back(pos + n >= raw.size() ? 1 : 0);
        z.push_back(uint8_t(n & 0xFF)); z.push_back(uint8_t(n >> 8));
        z.push_back(uint8_t(~n & 0xFF)); z.push_back(uint8_t((~n >> 8) & 0xFF));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
        pos += n;
        if (raw.empty()) break;
    }
    be32(z, (b << 16) | a);
    chunk(f, "IDAT", z);
    chunk(f, "IEND", {});
    std::fclose(f);
    return true;
}

// Police 3x5 minimale (les lettres et chiffres utilises dans les legendes).
static const char* glyphe(char c) {
    switch (c) {
        case '0': return "111101101101111"; case '1': return "010110010010111";
        case '2': return "111001111100111"; case '3': return "111001111001111";
        case '4': return "101101111001001"; case '5': return "111100111001111";
        case '6': return "111100111101111"; case '7': return "111001001001001";
        case '8': return "111101111101111"; case '9': return "111101111001111";
        case 'A': return "010101111101101"; case 'C': return "111100100100111";
        case 'D': return "110101101101110"; case 'E': return "111100110100111";
        case 'F': return "111100110100100"; case 'G': return "111100101101111";
        case 'I': return "111010010010111"; case 'L': return "100100100100111";
        case 'M': return "101111111101101"; case 'N': return "110101101101101";
        case 'O': return "111101101101111"; case 'R': return "110101110101101";
        case 'S': return "111100111001111"; case 'T': return "111010010010010";
        case 'U': return "101101101101111"; case 'V': return "101101101101010";
        case 'P': return "111101111100100"; case 'B': return "110101110101110";
        case '-': return "000000111000000"; case '.': return "000000000000010";
        default: return nullptr;
    }
}
static void texte(Image& im, int x, int y, const std::string& s, int k, uint8_t r, uint8_t g, uint8_t b) {
    for (char c : s) {
        const char* gl = glyphe(c);
        if (gl) {
            for (int i = 0; i < 15; ++i)
                if (gl[i] == '1') im.rect(x + (i % 3) * k, y + (i / 3) * k, x + (i % 3) * k + k - 1, y + (i / 3) * k + k - 1, r, g, b);
        }
        x += 4 * k;
    }
}

struct Resultat {
    float yTeteMin, yTeteFin, xTeteFin;
};

// Rejoue le geste et dessine. L'image : 640 x 360, 100 pixels par metre, le sol a y = 0.
static Resultat rejouer(bool aplatir, const char* png, const char* titre) {
    const float pitch = -60.f * 3.14159265f / 180.f;  // on regarde ses pieds, 60 degres sous l'horizon
    const Pose pose = {{0.f, 1.6f, 0.f}, {std::cos(pitch), std::sin(pitch), 0.f}, {0.3f, 1.1f, 0.2f}};
    const float dt = 1.f / 72.f;
    Vec3 decalage = {0.f, 0.f, 0.f};  // le seul etat modifie : le monde, pas la pose

    Image im(640, 360);
    const int sol = 260;  // ligne de pixels du sol
    im.rect(0, sol, 639, 359, 235, 205, 205);  // dessous du sol, en rose
    im.rect(0, sol, 639, sol + 1, 40, 40, 40);
    for (int m = 0; m <= 6; ++m) {  // graduations tous les metres
        im.rect(20 + m * 100, sol - 4, 20 + m * 100, sol + 4, 90, 90, 90);
        texte(im, 17 + m * 100, sol + 8, std::to_string(m), 2, 90, 90, 90);
    }
    Resultat res = {1.6f, 1.6f, 0.f};
    for (int i = 0; i <= 90; ++i) {
        // Tout ce qui est ancre dans le monde recoit le meme decalage : tete ET main.
        const Vec3 teteMonde = pose.tete + decalage;
        const Vec3 mainMonde = pose.main + decalage;
        if (i % 6 == 0) {
            im.disque(20 + int(teteMonde.x * 100), sol - int(teteMonde.y * 100), 4, 200, 30, 30);
            im.rect(20 + int(mainMonde.x * 100) - 3, sol - int(mainMonde.y * 100) - 3,
                    20 + int(mainMonde.x * 100) + 3, sol - int(mainMonde.y * 100) + 3, 30, 60, 200);
        }
        if (teteMonde.y < res.yTeteMin) res.yTeteMin = teteMonde.y;
        res.yTeteFin = teteMonde.y;
        res.xTeteFin = teteMonde.x;
        decalage = decalage + pas(pose, 1.f, aplatir, dt);
    }
    texte(im, 14, 12, titre, 3, 0, 0, 0);
    texte(im, 14, 40, "TETE", 2, 200, 30, 30);
    texte(im, 60, 40, "MAIN", 2, 30, 60, 200);
    texte(im, 520, sol - 14, "SOL", 2, 40, 40, 40);
    ecrirePng(im, png);
    return res;
}

int main() {
    initCrc();
    const Resultat a = rejouer(false, "regard-bas.png", "REGARD BAS SANS APLATIR");
    const Resultat b = rejouer(true, "corrige.png", "REGARD BAS APLATI");
    std::printf("fautif : tete la plus basse %.2f m, arrivee x=%.2f m, y=%.2f m\n", a.yTeteMin, a.xTeteFin, a.yTeteFin);
    std::printf("corrige : tete la plus basse %.2f m, arrivee x=%.2f m, y=%.2f m\n", b.yTeteMin, b.xTeteFin, b.yTeteFin);
    // Garde-fou : regard exactement vertical
    const Pose vertical = {{0.f, 1.6f, 0.f}, {0.f, -1.f, 0.f}, {0.f, 1.f, 0.f}};
    const Vec3 d = pas(vertical, 1.f, true, 1.f / 72.f);
    std::printf("regard vertical : decalage %.3f %.3f %.3f\n", d.x, d.y, d.z);
    return 0;
}
