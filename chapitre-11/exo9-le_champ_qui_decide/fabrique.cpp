// Exercice 9 : le champ qui decide.
//
// Une seule application, deux backends. Le choix est UN champ du descripteur de session
// (DescSession::backend), lu a UN seul endroit : la fonction Fabrique(), plus bas.
// Tout le reste (la boucle, la scene, le dessin) ne regarde jamais ce champ : il parle a
// l'interface ISession, rien d'autre.
//
// Pour changer de backend, on change UNE ligne, celle de main() marquee "LE CHAMP" :
//     desc.backend = Backend::Simulateur;      // simulateur.png
//     desc.backend = Backend::Casque;          // casque.png
// diff.txt est le diff -u de ce fichier entre les deux executions.
//
// Limite : il n'y a pas de casque ni de runtime OpenXR sur la machine qui a produit les
// captures. Le backend Casque ne peut donc pas s'ouvrir : la fabrique replie sur le simulateur,
// le journal le dit, et casque.png le dit aussi. Les images sont dessinees par le rendu
// logiciel de ce fichier.
//
// Usage : fabrique [image.png]

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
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
// Le descripteur : le choix du backend est une donnee, decidee une fois.
// ---------------------------------------------------------------------------

enum class Backend { Simulateur, Casque };

struct DescSession {
    Backend backend;  // <-- le champ qui decide
};

// ---------------------------------------------------------------------------
// L'interface que voit tout le code metier. Aucune methode ne dit quel backend on a.
// ---------------------------------------------------------------------------

class ISession {
public:
    virtual ~ISession() {}
    virtual const char *Nom() const = 0;
    virtual int LargeurOeil() const = 0;
    virtual int HauteurOeil() const = 0;
    virtual double LacetTete(int trame) const = 0;  // pose de tete, en degres
};

class SessionSimulateur : public ISession {
public:
    const char *Nom() const override { return "SIMULATEUR"; }
    int LargeurOeil() const override { return 640; }
    int HauteurOeil() const override { return 720; }
    double LacetTete(int trame) const override { return 5.0 + 1.5 * trame; }
};

class SessionCasque : public ISession {
public:
    // Un vrai backend chargerait ici le runtime OpenXR a l'execution (registre, manifeste,
    // bibliotheque), et rendrait nullptr s'il est absent. Dans ce banc, il est toujours absent.
    static std::unique_ptr<SessionCasque> Ouvrir() { return nullptr; }
    const char *Nom() const override { return "CASQUE"; }
    int LargeurOeil() const override { return 2080; }
    int HauteurOeil() const override { return 2096; }
    double LacetTete(int trame) const override { return 5.0 + 1.5 * trame; }
};

// ---------------------------------------------------------------------------
// La fabrique : le SEUL endroit du programme qui lit DescSession::backend.
// ---------------------------------------------------------------------------

struct Resultat {
    std::unique_ptr<ISession> session;
    bool repli;
    const char *demande;
};

Resultat Fabrique(const DescSession &desc) {
    Resultat r = {nullptr, false, "SIMULATEUR"};
    if (desc.backend == Backend::Casque) {  // LE SEUL TEST
        r.demande = "CASQUE";
        std::printf("fabrique : backend demande CASQUE\n");
        std::unique_ptr<SessionCasque> casque = SessionCasque::Ouvrir();
        if (casque) {
            r.session = std::move(casque);
            return r;
        }
        std::printf("fabrique : aucun runtime de casque trouve, repli sur le simulateur\n");
        r.repli = true;
    } else {
        std::printf("fabrique : backend demande SIMULATEUR\n");
    }
    r.session = std::make_unique<SessionSimulateur>();
    return r;
}

// ---------------------------------------------------------------------------
// Le code metier : la scene et la boucle. Identique sur les deux backends.
// ---------------------------------------------------------------------------

const int kLargeur = 800;
const int kHauteur = 400;
const double kChampDeg = 60.0;
const double kPixelsParDegre = kLargeur / kChampDeg;

struct Objet {
    double angle, largeur;
    int y0, y1;
    Couleur couleur;
};

const Objet kObjets[] = {
    {-14.0, 0.8, 90, 250, {60, 60, 60}},     // un coin de mur
    {-6.0, 7.0, 110, 250, {140, 90, 50}},    // la porte
    {10.0, 14.0, 200, 212, {110, 75, 40}},   // le plateau de la table
    {4.5, 1.2, 212, 250, {110, 75, 40}},     // un pied
    {15.5, 1.2, 212, 250, {110, 75, 40}},    // un autre pied
    {24.0, 8.0, 180, 250, {216, 204, 76}},   // le cube d'un metre
    {36.0, 8.0, 100, 180, {150, 190, 225}},  // une fenetre
};

void DessinerScene(Image &img, double lacetDeg) {
    img.Rect(0, 0, kLargeur, 250, {182, 178, 170});
    img.Rect(0, 250, kLargeur, kHauteur, {92, 88, 82});
    for (const Objet &o : kObjets) {
        const double centre = kLargeur / 2.0 + (o.angle - lacetDeg) * kPixelsParDegre;
        const double demi = o.largeur * 0.5 * kPixelsParDegre;
        img.Rect((int)std::lround(centre - demi), o.y0, (int)std::lround(centre + demi), o.y1, o.couleur);
    }
}

// Joue six trames et rend l'image de la trame 3.
Image Boucle(const ISession &session) {
    std::printf("session : %s, %d x %d par oeil\n", session.Nom(), session.LargeurOeil(), session.HauteurOeil());
    Image capture(kLargeur, kHauteur);
    for (int trame = 1; trame <= 6; ++trame) {
        const double lacet = session.LacetTete(trame);
        std::printf("trame %d : lacet %.2f\n", trame, lacet);
        if (trame == 3) DessinerScene(capture, lacet);
    }
    return capture;
}

}  // namespace

int main(int argc, char **argv) {
    const char *fichierPng = argc > 1 ? argv[1] : "capture.png";

    DescSession desc;
    desc.backend = Backend::Simulateur;  // LE CHAMP : la seule ligne qui change entre les deux executions

    Resultat r = Fabrique(desc);
    Image img = Boucle(*r.session);

    // Bandeau : ce qu'on a demande, ce qu'on a obtenu, et si un repli a eu lieu.
    img.Rect(0, 0, kLargeur, 72, {20, 20, 28});
    Ecrire(img, 8, 8, std::string("BACKEND DEMANDE : ") + r.demande, 3, {255, 255, 255});
    Ecrire(img, 8, 30, std::string("BACKEND OBTENU : ") + r.session->Nom(), 3, {255, 255, 255});
    if (r.repli)
        Ecrire(img, 8, 52, "REPLI : AUCUN CASQUE SUR CETTE MACHINE", 2, {255, 170, 90});
    else
        Ecrire(img, 8, 52, "PAS DE REPLI", 2, {140, 230, 150});

    if (!EcrirePng(img, fichierPng)) {
        std::printf("impossible d'ecrire %s\n", fichierPng);
        return 1;
    }
    std::printf("capture -> %s\n", fichierPng);
    return 0;
}
