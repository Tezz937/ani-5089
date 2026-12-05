// Exercice 10 : la boucle au bon endroit.
//
// Une trame stereo : ce qui ne depend pas de l'oeil se fait UNE fois, ce qui en depend se fait
// pour chaque oeil. Les deux versions sont ici : la version juste est active, la version fautive
// (la boucle des yeux autour de tout, mise a jour de la scene comprise) est en commentaire,
// entre les reperes [FAUTIVE-DEBUT] et [FAUTIVE-FIN].
//
// Limite : il n'y a ni casque ni carte graphique. Les couts (gpu, cpu) sont ceux d'un MODELE :
// chaque poste ajoute son cout fixe (en microsecondes) a chaque fois qu'il est appele, avec une
// variation deterministe de plus ou moins 3 %. Ils suivent donc exactement la structure de la
// boucle, mais ce ne sont pas des mesures d'un vrai processeur ou d'une vraie carte. La position,
// elle, est calculee pour de vrai par la mise a jour de scene.
//
// Usage : trame [image.png]    ecrit les vingt lignes du releve sur la sortie

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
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
// Le monde : un objet qui avance a vitesse constante, et les compteurs de la trame.
// ---------------------------------------------------------------------------

const int kTrames = 20;
const int kYeux = 2;
const long long kPasUs = 13888;       // un pas de 72 Hz, en microsecondes
const long long kVitesse = 5000;      // milliemes d'unite par seconde

// Couts du modele, en microsecondes, pour un appel.
const long long kCoutScene = 2000;       // cpu
const long long kCoutOmbres = 410;       // gpu (ne depend pas de l'oeil)
const long long kCoutElimination = 300;  // cpu
const long long kCoutOrdres = 900;       // cpu, par oeil
const long long kCoutPixels = 4130;      // gpu, par oeil

struct Monde {
    long long temps = 0;  // microsecondes simulees
    int misesAJour = 0;   // mises a jour de la scene pendant la trame
    long long gpu = 0, cpu = 0;
    int trame = 0;
};

// Variation deterministe de plus ou moins 3 %, selon la trame et le poste.
long long Cout(long long base, int trame, int poste) {
    const int j = (trame * 37 + poste * 101) % 7 - 3;  // -3 .. +3
    return base * (100 + j) / 100;
}

// La position de l'objet : vitesse * temps ecoule (microsecondes) / 1000000.
long long Position(const Monde &m) { return kVitesse * m.temps / 1000000; }

// Les postes. Chacun fait son travail et ajoute son cout.
void MettreAJourLaScene(Monde &m, long long pasUs) {
    m.temps += pasUs;  // le pas de temps est applique ici : un appel = un pas
    ++m.misesAJour;
    m.cpu += Cout(kCoutScene, m.trame, 1);
}
void CalculerLesOmbres(Monde &m) { m.gpu += Cout(kCoutOmbres, m.trame, 2); }
void EliminerLesObjets(Monde &m) { m.cpu += Cout(kCoutElimination, m.trame, 3); }
void RendreOeil(Monde &m, int oeil) {
    m.cpu += Cout(kCoutOrdres, m.trame, 4 + oeil);   // les ordres de cet oeil
    m.gpu += Cout(kCoutPixels, m.trame, 6 + oeil);   // les pixels de cet oeil
}

// ---------------------------------------------------------------------------
// La trame.
// ---------------------------------------------------------------------------

void JouerLaTrame(Monde &m) {
    // [JUSTE-DEBUT]
    MettreAJourLaScene(m, kPasUs);  // une fois
    CalculerLesOmbres(m);           // une fois
    EliminerLesObjets(m);           // une fois : un volume qui englobe les deux yeux
    for (int oeil = 0; oeil < kYeux; ++oeil) {
        RendreOeil(m, oeil);        // deux fois, et c'est tout
    }
    // [JUSTE-FIN]

    // [FAUTIVE-DEBUT]
    // for (int oeil = 0; oeil < kYeux; ++oeil) {
    //     MettreAJourLaScene(m, kPasUs);  // FAUTE : le pas de temps est applique deux fois
    //     CalculerLesOmbres(m);           // FAUTE : les ombres du soleil sont les memes des deux cotes
    //     EliminerLesObjets(m);           // FAUTE : on elimine deux fois
    //     RendreOeil(m, oeil);
    // }
    // [FAUTIVE-FIN]
}

// ---------------------------------------------------------------------------
// La capture : la piste, la position de l'objet a la derniere trame, et la position qu'il aurait
// du avoir (un seul pas de temps par trame).
// ---------------------------------------------------------------------------

Image Capture(const std::vector<long long> &positions, int misesAJour) {
    const int L = 800, H = 400;
    Image img(L, H);
    img.Rect(0, 0, L, H, {182, 178, 170});
    img.Rect(0, 0, L, 72, {20, 20, 28});
    img.Rect(0, 250, L, H, {92, 88, 82});
    const double echelle = 700.0 / 3000.0;  // pixels par millieme d'unite
    const int x0 = 50;
    // la regle, de 0 a 3000
    for (int g = 0; g <= 3000; g += 500) {
        const int x = x0 + (int)std::lround(g * echelle);
        img.Rect(x, 262, x + 2, 276, {255, 255, 255});
        Ecrire(img, x - 10, 282, std::to_string(g), 2, {255, 255, 255});
    }
    img.Rect(x0, 276, x0 + 700, 278, {255, 255, 255});
    // la position qu'il aurait du avoir : un seul pas de temps par trame
    const long long attendue = kVitesse * (long long)positions.size() * kPasUs / 1000000;
    const long long obtenue = positions.back();
    // la trace : une marque par trame (positions obtenues)
    for (size_t i = 0; i < positions.size(); ++i) {
        const int x = x0 + (int)std::lround(positions[i] * echelle);
        img.Rect(x - 1, 238, x + 1, 256, {60, 60, 60});
    }
    const int xa = x0 + (int)std::lround(attendue * echelle);
    const int xo = x0 + (int)std::lround(obtenue * echelle);
    img.Contour(xa - 22, 190, xa + 22, 256, 3, {255, 255, 255});     // ou il devrait etre
    img.Rect(xo - 20, 192, xo + 20, 254, {216, 204, 76});            // ou il est
    img.Contour(xo - 20, 192, xo + 20, 254, 2, {90, 70, 20});
    char t[160];
    Ecrire(img, 8, 6, misesAJour == 2 ? "AVANT : LA SCENE EST MISE A JOUR 2 FOIS PAR TRAME" : "APRES : UNE MISE A JOUR PAR TRAME", 2,
           {255, 255, 255});
    std::snprintf(t, sizeof t, "TRAME %d   POSITION %lld   POSITION ATTENDUE %lld", (int)positions.size(), obtenue, attendue);
    Ecrire(img, 8, 28, t, 2, {140, 220, 255});
    Ecrire(img, 8, 50, "BLOC JAUNE : OU IL EST   CONTOUR BLANC : OU IL DEVRAIT ETRE", 2, {255, 200, 120});
    return img;
}

}  // namespace

int main(int argc, char **argv) {
    Monde m;
    std::vector<long long> positions;
    int dernieresMisesAJour = 0;
    for (int n = 1; n <= kTrames; ++n) {
        m.trame = n;
        m.misesAJour = 0;
        m.gpu = 0;
        m.cpu = 0;
        JouerLaTrame(m);
        positions.push_back(Position(m));
        dernieresMisesAJour = m.misesAJour;
        std::printf("trame : %d, gpu : %lld, cpu : %lld, scene : %d, position : %lld\n", n, m.gpu, m.cpu, m.misesAJour,
                    Position(m));
    }
    if (argc > 1) {
        if (!EcrirePng(Capture(positions, dernieresMisesAJour), argv[1])) {
            std::fprintf(stderr, "impossible d'ecrire %s\n", argv[1]);
            return 1;
        }
    }
    return 0;
}
