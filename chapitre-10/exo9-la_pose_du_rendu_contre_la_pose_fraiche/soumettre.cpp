// Exercice 9 : la pose du rendu, contre la pose fraiche.
//
// Banc sans fenetre ni carte graphique. La tete tourne de 1,5 degre par trame
// (72 trames par seconde, soit 108 degres par seconde). A chaque trame :
//   - on dessine avec la pose de la tete a l'instant n ;
//   - le rendu dure une trame : au moment de l'affichage, la tete est a l'instant n + 1 ;
//   - on soumet une couche de projection, qui porte une pose et un champ de vision ;
//   - le compositeur connait la pose reelle a l'affichage, calcule reel - soumis,
//     et decale l'image de cet ecart.
// Limite du banc : il n'y a aucune latence entre la soumission et l'affichage. La pose
// "fraiche", redemandee juste avant de soumettre, est donc exactement la pose reelle.
//
// Les captures sont dessinees par le rendu logiciel de ce fichier (une scene aux
// dimensions de la salle), pas par MaSalle.
// Usage : soumettre [fichier.png]   (rendu.png par defaut)

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {

// ---------------------------------------------------------------------------
// Le modele : une tete qui tourne, une couche de projection, un compositeur.
// ---------------------------------------------------------------------------

const double kDegParTrame = 1.5;  // 1,5 degre par trame
const double kChampDeg = 60.0;    // champ de vision horizontal de la couche

// Lacet de la tete, en degres, a l'instant t exprime en trames.
double LacetTete(double t) { return 5.0 + kDegParTrame * t; }

// Ce que la couche de projection porte : la pose et le champ utilises au RENDU.
struct Couche {
    double lacetDeg;
    double champDeg;
};

int Centiemes(double degres) { return (int)std::lround(degres * 100.0); }

std::string Texte(int centiemes) {
    char tampon[32];
    const int a = centiemes < 0 ? -centiemes : centiemes;
    std::snprintf(tampon, sizeof tampon, "%s%d.%02d", centiemes < 0 ? "-" : "", a / 100, a % 100);
    return tampon;
}

// Meme regle que l'exercice 1 : le verdict se lit sur les valeurs absolues.
const char *Verdict(int sans, int avec) {
    const int as = sans < 0 ? -sans : sans;
    const int aa = avec < 0 ? -avec : avec;
    if (avec == 0) return "JUSTE";
    if (aa < as) return "PARTIEL";
    if (aa == as) return "SANS EFFET";
    return "PIRE";
}

// ---------------------------------------------------------------------------
// Un tout petit rendu logiciel, et un ecrivain PNG (sans bibliotheque).
// ---------------------------------------------------------------------------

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
// La scene : quelques objets de la salle, places par leur angle (en degres).
// ---------------------------------------------------------------------------

const int kLargeur = 800;
const int kHauteur = 400;
const double kPixelsParDegre = kLargeur / kChampDeg;

struct Objet {
    double angle, largeur;  // centre et largeur, en degres
    int y0, y1;
    Couleur couleur;
};

const Objet kObjets[] = {
    {-14.0, 0.8, 80, 300, {60, 60, 60}},      // un coin de mur
    {-6.0, 7.0, 120, 300, {140, 90, 50}},     // la porte
    {10.0, 14.0, 240, 256, {110, 75, 40}},    // le plateau de la table
    {4.5, 1.2, 256, 300, {110, 75, 40}},      // un pied
    {15.5, 1.2, 256, 300, {110, 75, 40}},     // un autre pied
    {24.0, 8.0, 216, 300, {216, 204, 76}},    // le cube d'un metre
    {36.0, 8.0, 130, 230, {150, 190, 225}},   // une fenetre
};

void Boite(const Objet &o, double lacetVu, int &x0, int &x1) {
    const double centre = kLargeur / 2.0 + (o.angle - lacetVu) * kPixelsParDegre;
    const double demi = o.largeur * 0.5 * kPixelsParDegre;
    x0 = (int)std::lround(centre - demi);
    x1 = (int)std::lround(centre + demi);
}

// Ce que l'oeil voit : l'image dessinee pour `rendu`, decalee par le compositeur de `correction`.
// Les contours blancs montrent ou la scene DEVRAIT etre, vue depuis la tete reelle.
Image Capture(const Couche &rendu, double reel, double correction, const std::string &ligne1,
              const std::string &ligne2, const std::string &ligne3) {
    Image img(kLargeur, kHauteur);
    img.Rect(0, 0, kLargeur, 300, {182, 178, 170});       // mur
    img.Rect(0, 300, kLargeur, kHauteur, {92, 88, 82});   // sol
    const double lacetAffiche = rendu.lacetDeg + correction;
    for (const Objet &o : kObjets) {
        int x0, x1;
        Boite(o, lacetAffiche, x0, x1);
        img.Rect(x0, o.y0, x1, o.y1, o.couleur);
    }
    for (const Objet &o : kObjets) {
        int x0, x1;
        Boite(o, reel, x0, x1);
        img.Contour(x0, o.y0, x1, o.y1, 2, {255, 255, 255});
    }
    img.Rect(0, 0, kLargeur, 72, {20, 20, 28});
    Ecrire(img, 8, 6, ligne1, 3, {255, 255, 255});
    Ecrire(img, 8, 26, ligne2, 3, {255, 220, 90});
    Ecrire(img, 8, 46, ligne3, 3, {140, 220, 255});
    img.Rect(0, 372, kLargeur, kHauteur, {20, 20, 28});
    Ecrire(img, 8, 378, "IMAGE VUE = SCENE EN COULEURS   CONTOUR BLANC = OU ELLE DEVRAIT ETRE", 2,
           {255, 255, 255});
    return img;
}

}  // namespace

int main(int argc, char **argv) {
    const char *fichierPng = argc > 1 ? argv[1] : "rendu.png";
    const int trameCapture = 3;  // la meme trame pour les deux captures

    for (int n = 0; n < 6; ++n) {
        // La pose avec laquelle on dessine : on la GARDE, avec le champ de vision.
        const Couche rendu = {LacetTete(n), kChampDeg};
        // Ce que le compositeur connait au moment de l'affichage : la vraie pose.
        const double reel = LacetTete(n + 1.0);

        // --- Version juste : on resoumet telles quelles les vues employees au rendu.
        const Couche soumise = rendu;
        const char *version = "SOUMIS = POSE DU RENDU";

        // --- Version fautive (en commentaire) : redemander les vues juste avant de soumettre,
        //     pour l'instant courant. La tete a bouge depuis le rendu : c'est la pose fraiche.
        // const Couche soumise = {LacetTete(n + 1.0), rendu.champDeg};
        // const char *version = "SOUMIS = POSE FRAICHE";

        const int sans = Centiemes(rendu.lacetDeg - reel);
        const int avec = Centiemes(rendu.lacetDeg - soumise.lacetDeg);
        const char *verdict = Verdict(sans, avec);

        std::printf("trame %d : rendu %s, reel %s, soumis %s, SANS %s AVEC %s %s\n", n,
                    Texte(Centiemes(rendu.lacetDeg)).c_str(), Texte(Centiemes(reel)).c_str(),
                    Texte(Centiemes(soumise.lacetDeg)).c_str(), Texte(sans).c_str(),
                    Texte(avec).c_str(), verdict);

        if (n == trameCapture) {
            // Le compositeur decale l'image de reel - soumis.
            const double correction = reel - soumise.lacetDeg;
            const Image img =
                Capture(rendu, reel, correction,
                        "TRAME " + std::to_string(n) + "  RENDU " + Texte(Centiemes(rendu.lacetDeg)) +
                            "  REEL " + Texte(Centiemes(reel)) + "  SOUMIS " +
                            Texte(Centiemes(soumise.lacetDeg)),
                        "SANS " + Texte(sans) + "  AVEC " + Texte(avec) + "  " + verdict, version);
            if (!EcrirePng(img, fichierPng)) {
                std::printf("impossible d'ecrire %s\n", fichierPng);
                return 1;
            }
            std::printf("capture de la trame %d -> %s\n", n, fichierPng);
        }
    }
    return 0;
}
