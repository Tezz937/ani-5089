// Exercice 9 : l'interrupteur qui diagnostique.
//
// Une petite salle rendue en logiciel (rayons), avec deux postes lourds, chacun derriere un
// INTERRUPTEUR qui se pose a l'execution, sans recompiler :
//   --ombres=0|1   les ombres du soleil (ici, l'ombre du cube sur le sol)
//   --post=0|1     le post-traitement : une occultation ambiante en espace ecran
// Autres reglages : --lacet=<degres> pour la pose, --png=<fichier> pour la capture,
// --metrique pour mesurer le striage vertical sur le mur de gauche.
//
// Les deux captures d'un diagnostic doivent avoir la MEME pose : la pose n'est pas un hasard,
// c'est un argument (par defaut 0 degre), et rien dans le rendu ne depend de l'horloge.
//
// Usage :  interrupteurs --post=1 --png=avec.png
//          interrupteurs --post=0 --png=sans.png
//
// Limite : c'est un banc logiciel sans casque. L'effet est ecrit pour reproduire le cas du
// chapitre (des murs rayes par un effet ecran), pas pour imiter un moteur precis.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {
struct Couleur {
    uint8_t r, g, b;
};

struct Image {
    int w, h;
    std::vector<uint8_t> rgb;
    Image(int largeur, int hauteur) : w(largeur), h(hauteur), rgb((size_t)largeur * hauteur * 3, 0) {}

    void Rect(int x0, int y0, int x1, int y1, Couleur c) {
        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                if (x < 0 || y < 0 || x >= w || y >= h) continue;
                uint8_t *p = &rgb[((size_t)y * w + x) * 3];
                p[0] = c.r;
                p[1] = c.g;
                p[2] = c.b;
            }
        }
    }
    void Contour(int x0, int y0, int x1, int y1, int e, Couleur c) {
        Rect(x0, y0, x1, y0 + e, c);
        Rect(x0, y1 - e, x1, y1, c);
        Rect(x0, y0, x0 + e, y1, c);
        Rect(x1 - e, y0, x1, y1, c);
    }
};

// Police 3 x 5 : majuscules, chiffres et quelques signes.
struct Glyphe {
    char c;
    const char *l[5];
};
const Glyphe kPolice[] = {
    {'A', {"010", "101", "111", "101", "101"}}, {'B', {"110", "101", "110", "101", "110"}},
    {'C', {"011", "100", "100", "100", "011"}}, {'D', {"110", "101", "101", "101", "110"}},
    {'E', {"111", "100", "110", "100", "111"}}, {'F', {"111", "100", "110", "100", "100"}},
    {'G', {"011", "100", "101", "101", "011"}}, {'H', {"101", "101", "111", "101", "101"}},
    {'I', {"111", "010", "010", "010", "111"}}, {'J', {"001", "001", "001", "101", "010"}},
    {'K', {"101", "101", "110", "101", "101"}}, {'L', {"100", "100", "100", "100", "111"}},
    {'M', {"101", "111", "111", "101", "101"}}, {'N', {"110", "101", "101", "101", "101"}},
    {'O', {"010", "101", "101", "101", "010"}}, {'P', {"110", "101", "110", "100", "100"}},
    {'Q', {"010", "101", "101", "110", "011"}}, {'R', {"110", "101", "110", "101", "101"}},
    {'S', {"011", "100", "010", "001", "110"}}, {'T', {"111", "010", "010", "010", "010"}},
    {'U', {"101", "101", "101", "101", "111"}}, {'V', {"101", "101", "101", "101", "010"}},
    {'W', {"101", "101", "111", "111", "101"}}, {'X', {"101", "101", "010", "101", "101"}},
    {'Y', {"101", "101", "010", "010", "010"}}, {'Z', {"111", "001", "010", "100", "111"}},
    {'0', {"111", "101", "101", "101", "111"}}, {'1', {"010", "110", "010", "010", "111"}},
    {'2', {"110", "001", "010", "100", "111"}}, {'3', {"110", "001", "010", "001", "110"}},
    {'4', {"101", "101", "111", "001", "001"}}, {'5', {"111", "100", "110", "001", "110"}},
    {'6', {"011", "100", "111", "101", "111"}}, {'7', {"111", "001", "010", "010", "010"}},
    {'8', {"111", "101", "111", "101", "111"}}, {'9', {"111", "101", "111", "001", "110"}},
    {'.', {"000", "000", "000", "000", "010"}}, {':', {"000", "010", "000", "010", "000"}},
    {'-', {"000", "000", "111", "000", "000"}}, {'+', {"000", "010", "111", "010", "000"}},
    {'=', {"000", "111", "000", "111", "000"}}, {'/', {"001", "001", "010", "100", "100"}},
    {'(', {"010", "100", "100", "100", "010"}}, {')', {"010", "001", "001", "001", "010"}},
};

void Ecrire(Image &img, int x, int y, const std::string &s, int echelle, Couleur c) {
    for (char ch : s) {
        for (const Glyphe &g : kPolice) {
            if (g.c != ch) continue;
            for (int ry = 0; ry < 5; ++ry)
                for (int rx = 0; rx < 3; ++rx)
                    if (g.l[ry][rx] == '1')
                        img.Rect(x + rx * echelle, y + ry * echelle, x + (rx + 1) * echelle,
                                 y + (ry + 1) * echelle, c);
            break;
        }
        x += 4 * echelle;
    }
}

uint32_t Crc32(const uint8_t *d, size_t n, uint32_t crc) {
    static uint32_t table[256];
    static bool prete = false;
    if (!prete) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
        prete = true;
    }
    for (size_t i = 0; i < n; ++i) crc = table[(crc ^ d[i]) & 0xFFu] ^ (crc >> 8);
    return crc;
}

void Octets32(std::vector<uint8_t> &v, uint32_t x) {
    v.push_back((uint8_t)(x >> 24));
    v.push_back((uint8_t)(x >> 16));
    v.push_back((uint8_t)(x >> 8));
    v.push_back((uint8_t)x);
}

void Bloc(FILE *f, const char *type, const std::vector<uint8_t> &donnees) {
    std::vector<uint8_t> tete;
    Octets32(tete, (uint32_t)donnees.size());
    std::fwrite(tete.data(), 1, 4, f);
    std::vector<uint8_t> corps(type, type + 4);
    corps.insert(corps.end(), donnees.begin(), donnees.end());
    std::fwrite(corps.data(), 1, corps.size(), f);
    std::vector<uint8_t> crc;
    Octets32(crc, Crc32(corps.data(), corps.size(), 0xFFFFFFFFu) ^ 0xFFFFFFFFu);
    std::fwrite(crc.data(), 1, 4, f);
}

// PNG 8 bits RVB, flux zlib en blocs non compresses (valide, simple).
bool EcrirePng(const Image &img, const char *chemin) {
    std::vector<uint8_t> brut;
    for (int y = 0; y < img.h; ++y) {
        brut.push_back(0);
        brut.insert(brut.end(), img.rgb.begin() + (size_t)y * img.w * 3,
                    img.rgb.begin() + (size_t)(y + 1) * img.w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    for (size_t pos = 0; pos < brut.size();) {
        const size_t n = std::min<size_t>(65535, brut.size() - pos);
        z.push_back(pos + n == brut.size() ? 1 : 0);
        z.push_back((uint8_t)(n & 0xFF));
        z.push_back((uint8_t)(n >> 8));
        z.push_back((uint8_t)(~n & 0xFF));
        z.push_back((uint8_t)((~n >> 8) & 0xFF));
        z.insert(z.end(), brut.begin() + pos, brut.begin() + pos + n);
        pos += n;
    }
    uint32_t a = 1, b = 0;
    for (uint8_t o : brut) {
        a = (a + o) % 65521u;
        b = (b + a) % 65521u;
    }
    Octets32(z, (b << 16) | a);

    FILE *f = std::fopen(chemin, "wb");
    if (!f) return false;
    const uint8_t signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    std::fwrite(signature, 1, 8, f);
    std::vector<uint8_t> ihdr;
    Octets32(ihdr, (uint32_t)img.w);
    Octets32(ihdr, (uint32_t)img.h);
    ihdr.push_back(8);  // profondeur
    ihdr.push_back(2);  // RVB
    ihdr.push_back(0);
    ihdr.push_back(0);
    ihdr.push_back(0);
    Bloc(f, "IHDR", ihdr);
    Bloc(f, "IDAT", z);
    Bloc(f, "IEND", {});
    std::fclose(f);
    return true;
}


// ---------------------------------------------------------------------------
// Les interrupteurs : un nom, un etat, un seul endroit pour les lire.
// ---------------------------------------------------------------------------

struct Interrupteurs {
    bool ombres = true;
    bool post = true;
};

// Lit "--nom=valeur" ; rend vrai si l'argument est celui-ci.
bool Option(const char *arg, const char *nom, std::string &valeur) {
    const std::string prefixe = std::string("--") + nom + "=";
    if (std::strncmp(arg, prefixe.c_str(), prefixe.size()) != 0) return false;
    valeur = arg + prefixe.size();
    return true;
}

// ---------------------------------------------------------------------------
// La scene : une salle (boite), un cube, un soleil.
// ---------------------------------------------------------------------------

const int kLargeur = 800;
const int kHauteur = 400;
const double kTanH = 0.9;
const double kTanV = 0.45;

struct Vec {
    double x, y, z;
};

Vec Normaliser(Vec v) {
    const double n = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return {v.x / n, v.y / n, v.z / n};
}

// Le cube : une boite alignee sur les axes, posee sur le sol.
const Vec kCubeMin = {-1.3, -1.5, 3.0};
const Vec kCubeMax = {-0.3, -0.5, 4.0};

// Distance d'entree d'un rayon dans une boite (methode des plaques) ; negatif si manque.
double RayonBoite(Vec o, Vec d, Vec mn, Vec mx) {
    double t0 = 0.0, t1 = 1e30;
    const double os[3] = {o.x, o.y, o.z}, ds[3] = {d.x, d.y, d.z};
    const double a[3] = {mn.x, mn.y, mn.z}, b[3] = {mx.x, mx.y, mx.z};
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(ds[i]) < 1e-12) {
            if (os[i] < a[i] || os[i] > b[i]) return -1.0;
            continue;
        }
        double ta = (a[i] - os[i]) / ds[i], tb = (b[i] - os[i]) / ds[i];
        if (ta > tb) std::swap(ta, tb);
        t0 = std::max(t0, ta);
        t1 = std::min(t1, tb);
        if (t0 > t1) return -1.0;
    }
    return t0 > 1e-6 ? t0 : -1.0;
}

struct Pixel {
    double lum[3];  // couleur eclairee, 0..1
    double profondeur;  // distance le long de l'axe de la camera
};

Pixel Rendre(int x, int y, double lacetDeg, bool ombres) {
    const double u = (x + 0.5 - kLargeur / 2.0) / (kLargeur / 2.0) * kTanH;
    const double v = -(y + 0.5 - kHauteur / 2.0) / (kHauteur / 2.0) * kTanV;
    const double a = lacetDeg * 3.14159265358979 / 180.0;
    Vec d = Normaliser({u * std::cos(a) + std::sin(a), v, -u * std::sin(a) + std::cos(a)});
    // La salle : x dans [-2, 2], y dans [-1.5, 1.5], z dans [-1, 6]. La camera est a l'origine.
    const Vec o = {0, 0, 0};
    double t = 1e30;
    int plan = -1;
    auto essai = [&](double plane, double origine, double dir, int id) {
        if (std::fabs(dir) < 1e-12) return;
        const double ti = (plane - origine) / dir;
        if (ti > 1e-6 && ti < t) {
            t = ti;
            plan = id;
        }
    };
    essai(-2.0, o.x, d.x, 0);  // mur de gauche
    essai(2.0, o.x, d.x, 1);   // mur de droite
    essai(-1.5, o.y, d.y, 2);  // sol
    essai(1.5, o.y, d.y, 3);   // plafond
    essai(6.0, o.z, d.z, 4);   // mur du fond
    essai(-1.0, o.z, d.z, 5);  // mur derriere (rarement visible)
    const double tc = RayonBoite(o, d, kCubeMin, kCubeMax);
    if (tc > 0 && tc < t) {
        t = tc;
        plan = 6;
    }
    const Vec p = {o.x + d.x * t, o.y + d.y * t, o.z + d.z * t};

    static const double couleurs[7][3] = {
        {0.78, 0.74, 0.68}, {0.78, 0.74, 0.68}, {0.36, 0.34, 0.31}, {0.88, 0.88, 0.86},
        {0.72, 0.69, 0.64}, {0.7, 0.7, 0.7},    {0.85, 0.78, 0.30}};
    double c[3] = {couleurs[plan][0], couleurs[plan][1], couleurs[plan][2]};
    // Une porte sur le mur du fond.
    if (plan == 4 && p.x > -1.0 && p.x < -0.2 && p.y < 0.6) {
        c[0] = 0.55; c[1] = 0.35; c[2] = 0.2;
    }
    // Eclairage : ambiant doux + un peu de soleil, sans texture : les murs sont lisses.
    const Vec soleil = Normaliser({-0.5, 1.0, -0.4});
    double ombre = 1.0;
    if (ombres && plan == 2) {
        const Vec pe = {p.x, p.y + 1e-4, p.z};
        if (RayonBoite(pe, soleil, kCubeMin, kCubeMax) > 0) ombre = 0.55;
    }
    const double clair = (0.72 + 0.08 * (p.y + 1.5) / 3.0) * ombre;
    Pixel r;
    for (int i = 0; i < 3; ++i) r.lum[i] = c[i] * clair;
    r.profondeur = t * d.z;
    return r;
}

// ---------------------------------------------------------------------------
// Le post-traitement : une occultation ambiante en espace ecran, volontairement simple.
// Pour chaque pixel : quatre echantillons autour, dont la direction de depart change avec la
// colonne (un motif qui se repete tous les 4 pixels), compares a la profondeur du pixel.
// Il n'y a PAS de passe de flou apres : c'est ce qui laisse le motif visible.
// ---------------------------------------------------------------------------

void PostTraitement(const std::vector<uint8_t> &prof8, std::vector<double> &image) {
    const double rayon = 5.0;
    std::vector<double> copie = image;
    for (int y = 0; y < kHauteur; ++y) {
        for (int x = 0; x < kLargeur; ++x) {
            const int centre = prof8[(size_t)y * kLargeur + x];
            const double depart = (x & 3) * (3.14159265358979 / 8.0);  // motif de 4 colonnes
            int occulte = 0;
            for (int k = 0; k < 4; ++k) {
                const double ang = depart + k * (3.14159265358979 / 2.0);
                const int sx = x + (int)std::lround(rayon * std::cos(ang));
                const int sy = y + (int)std::lround(rayon * std::sin(ang));
                if (sx < 0 || sy < 0 || sx >= kLargeur || sy >= kHauteur) continue;
                if (prof8[(size_t)sy * kLargeur + sx] < centre) ++occulte;  // pas de biais
            }
            const double f = 1.0 - 0.14 * occulte;
            for (int i = 0; i < 3; ++i) image[((size_t)y * kLargeur + x) * 3 + i] = copie[((size_t)y * kLargeur + x) * 3 + i] * f;
        }
    }
}

double Luminance(const std::vector<double> &image, int x, int y) {
    const size_t i = ((size_t)y * kLargeur + x) * 3;
    return 0.299 * image[i] + 0.587 * image[i + 1] + 0.114 * image[i + 2];
}

// Striage vertical : ecart moyen de luminance entre colonnes voisines, sur le mur de gauche.
double Striage(const std::vector<double> &image) {
    double somme = 0;
    int n = 0;
    for (int y = 150; y < 250; ++y)
        for (int x = 20; x < 180; ++x) {
            somme += std::fabs(Luminance(image, x + 1, y) - Luminance(image, x, y));
            ++n;
        }
    return somme / n * 1000.0;  // en milliemes
}

}  // namespace

int main(int argc, char **argv) {
    Interrupteurs sw;
    double lacet = 0.0;
    std::string png, etiquette;
    bool metrique = false;
    for (int i = 1; i < argc; ++i) {
        std::string v;
        if (Option(argv[i], "ombres", v)) sw.ombres = v != "0";
        else if (Option(argv[i], "post", v)) sw.post = v != "0";
        else if (Option(argv[i], "lacet", v)) lacet = std::atof(v.c_str());
        else if (Option(argv[i], "png", v)) png = v;
        else if (Option(argv[i], "etiquette", v)) etiquette = v;
        else if (std::strcmp(argv[i], "--metrique") == 0) metrique = true;
        else {
            std::printf("option inconnue : %s\n", argv[i]);
            return 2;
        }
    }
    std::printf("interrupteur ombres : %d\n", sw.ombres ? 1 : 0);
    std::printf("interrupteur post : %d\n", sw.post ? 1 : 0);
    std::printf("pose : lacet %.2f degres\n", lacet);

    std::vector<double> image((size_t)kLargeur * kHauteur * 3);
    std::vector<uint8_t> prof8((size_t)kLargeur * kHauteur);
    for (int y = 0; y < kHauteur; ++y)
        for (int x = 0; x < kLargeur; ++x) {
            const Pixel p = Rendre(x, y, lacet, sw.ombres);
            for (int i = 0; i < 3; ++i) image[((size_t)y * kLargeur + x) * 3 + i] = p.lum[i];
            prof8[(size_t)y * kLargeur + x] = (uint8_t)std::min(255.0, p.profondeur / 7.0 * 255.0);  // profondeur sur 8 bits
        }
    if (sw.post) PostTraitement(prof8, image);

    if (metrique) std::printf("striage du mur de gauche : %.2f milliemes\n", Striage(image));

    if (!png.empty()) {
        Image img(kLargeur, kHauteur);
        for (int y = 0; y < kHauteur; ++y)
            for (int x = 0; x < kLargeur; ++x) {
                const size_t i = ((size_t)y * kLargeur + x) * 3;
                uint8_t *q = &img.rgb[i];
                for (int k = 0; k < 3; ++k) q[k] = (uint8_t)std::min(255.0, std::max(0.0, image[i + k] * 255.0));
            }
        img.Rect(0, 0, kLargeur, 40, {20, 20, 28});
        Ecrire(img, 8, 6, etiquette.empty() ? "SALLE" : etiquette, 3, {255, 255, 255});
        char t[128];
        std::snprintf(t, sizeof t, "OMBRES : %s   POST : %s   LACET %.2f DEG", sw.ombres ? "OUI" : "NON",
                      sw.post ? "OUI" : "NON", lacet);
        Ecrire(img, 8, 26, t, 2, {140, 220, 255});
        if (!EcrirePng(img, png.c_str())) {
            std::printf("impossible d'ecrire %s\n", png.c_str());
            return 1;
        }
        std::printf("capture -> %s\n", png.c_str());
    }
    return 0;
}
