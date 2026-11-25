// Exercice 10 : la boucle qui ne reprend jamais.
//
// Banc sans fenetre ni carte graphique : un systeme minimal (trois etats : REPOS, ATTENDUE,
// COMMENCEE) et la boucle complete du chapitre :
//   pompe d'evenements, attente de trame, debut, synchronisation des actions,
//   rendu conditionnel, fin.
// On simule une pause (casque pose) : shouldRender vaut faux pendant cinq trames (8 a 12),
// puis revient a vrai.
//
//   Version fautive : la fin de trame est dans le test de rendu.
//   Version juste   : la fin de trame est HORS du test, appelee a chaque trame commencee.
//
// Limite du banc : un vrai runtime bloquerait pour toujours a l'attente de trame qui suit une
// trame jamais finie. Ici, l'attente rend la main avec un refus pour que le journal puisse
// continuer ; ces trames sont journalisees avec debut : 0.
// Les captures sont dessinees par le rendu logiciel de ce fichier, pas par MaSalle.
//
// Usage : boucle [fautive|juste] [journal.txt|-] [image.png|-]
//   fautive : journal.txt et avant.png (l'ecran fige)
//   juste   : apres.png (la reprise)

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
// Le systeme : la trame passe par trois etats, comme au chapitre.
// ---------------------------------------------------------------------------

const int kTrames = 20;
const int kDebutPause = 8;  // le casque est pose : shouldRender vaut faux de 8 a 12
const int kFinPause = 12;
const double kDegParTrame = 1.5;

double LacetTete(int trame) { return 5.0 + kDegParTrame * trame; }

enum class Etat { Repos, Attendue, Commencee };

struct Systeme {
    Etat etat = Etat::Repos;

    // Attend la trame suivante. Si une trame est restee ouverte, un vrai runtime attend
    // sans fin, sans rien dire : le banc rend faux pour pouvoir continuer a journaliser.
    bool AttendreTrame() {
        if (etat != Etat::Repos) return false;
        etat = Etat::Attendue;
        return true;
    }
    bool CommencerTrame() {
        if (etat != Etat::Attendue) return false;
        etat = Etat::Commencee;
        return true;
    }
    // La fin de trame ferme la trame, avec autant de couches qu'on a dessine (zero en pause).
    bool FinirTrame(int couches) {
        if (etat != Etat::Commencee) return false;
        couchesSoumises = couches;
        etat = Etat::Repos;
        return true;
    }
    // shouldRender, tel que le systeme le donne a chaque trame.
    bool DoitDessiner(int trame) const { return trame < kDebutPause || trame > kFinPause; }

    int couchesSoumises = 0;
};

struct Trame {
    int numero;
    bool rend, debut, fin;
};

// La boucle complete. `fautive` choisit ou se trouve la fin de trame.
std::vector<Trame> Executer(bool fautive) {
    Systeme systeme;
    std::vector<Trame> journal;
    for (int n = 1; n <= kTrames; ++n) {
        Trame t = {n, false, false, false};

        // 1. la pompe d'evenements (rien a pomper dans le banc)
        // 2. l'attente de trame
        if (!systeme.AttendreTrame()) {
            journal.push_back(t);  // la boucle est bloquee ici : ni debut, ni rendu, ni fin
            continue;
        }
        // 3. le debut de trame
        systeme.CommencerTrame();
        t.debut = true;
        // 4. la synchronisation des actions (rien a synchroniser dans le banc)

        // 5. le rendu conditionnel
        const bool doitDessiner = systeme.DoitDessiner(n);
        if (doitDessiner) {
            // localisation des vues, acquisition, rendu, liberation, remplissage de la couche
            t.rend = true;

            if (fautive) {
                // VERSION FAUTIVE : la fin de trame est DANS le test de rendu.
                systeme.FinirTrame(1);
                t.fin = true;
            }
        }

        if (!fautive) {
            // VERSION JUSTE : la fin de trame est HORS du test. Toujours appelee, une fois par
            // debut ; sans aucune couche quand on n'a rien dessine.
            systeme.FinirTrame(doitDessiner ? 1 : 0);
            t.fin = true;
        }

        journal.push_back(t);
    }
    return journal;
}

// ---------------------------------------------------------------------------
// La capture : ce que l'oeil voit a la derniere trame, et la frise des trames.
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
    {-14.0, 0.8, 90, 250, {60, 60, 60}},      // un coin de mur
    {-6.0, 7.0, 110, 250, {140, 90, 50}},     // la porte
    {10.0, 14.0, 200, 212, {110, 75, 40}},    // le plateau de la table
    {4.5, 1.2, 212, 250, {110, 75, 40}},      // un pied
    {15.5, 1.2, 212, 250, {110, 75, 40}},     // un autre pied
    {24.0, 8.0, 180, 250, {216, 204, 76}},    // le cube d'un metre
    {36.0, 8.0, 100, 180, {150, 190, 225}},   // une fenetre
};

void Boite(const Objet &o, double lacetVu, int &x0, int &x1) {
    const double centre = kLargeur / 2.0 + (o.angle - lacetVu) * kPixelsParDegre;
    const double demi = o.largeur * 0.5 * kPixelsParDegre;
    x0 = (int)std::lround(centre - demi);
    x1 = (int)std::lround(centre + demi);
}

Image Capture(const std::vector<Trame> &journal, bool fautive) {
    // L'ecran montre la derniere image rendue ; la tete, elle, a continue de tourner.
    int dernierRendu = 0;
    for (const Trame &t : journal)
        if (t.rend) dernierRendu = t.numero;
    const int derniere = journal.back().numero;
    const double lacetAffiche = LacetTete(dernierRendu);
    const double lacetReel = LacetTete(derniere);

    Image img(kLargeur, kHauteur);
    img.Rect(0, 0, kLargeur, 250, {182, 178, 170});
    img.Rect(0, 250, kLargeur, 290, {92, 88, 82});
    for (const Objet &o : kObjets) {
        int x0, x1;
        Boite(o, lacetAffiche, x0, x1);
        img.Rect(x0, o.y0, x1, o.y1, o.couleur);
    }
    for (const Objet &o : kObjets) {
        int x0, x1;
        Boite(o, lacetReel, x0, x1);
        img.Contour(x0, o.y0, x1, o.y1, 2, {255, 255, 255});
    }

    // Le bandeau du haut.
    img.Rect(0, 0, kLargeur, 72, {20, 20, 28});
    const std::string l1 = fautive ? "TRAME " + std::to_string(derniere) + "  ECRAN FIGE DEPUIS LA TRAME " +
                                         std::to_string(dernierRendu)
                                   : "TRAME " + std::to_string(derniere) + "  LA BOUCLE A REPRIS : IMAGE A JOUR";
    const std::string l2 = fautive ? "VERSION FAUTIVE : FIN DE TRAME DANS LE TEST DE RENDU"
                                   : "VERSION JUSTE : FIN DE TRAME HORS DU TEST DE RENDU";
    Ecrire(img, 8, 8, l1, 3, {255, 255, 255});
    Ecrire(img, 8, 30, l2, 3, fautive ? Couleur{255, 120, 100} : Couleur{140, 230, 150});
    Ecrire(img, 8, 52, "TETE " + std::to_string((int)std::lround(lacetReel * 100) / 100) + "." +
                           std::to_string(((int)std::lround(lacetReel * 100) % 100) / 10) + " DEG   IMAGE DE LA TRAME " +
                           std::to_string(dernierRendu),
           2, {140, 220, 255});

    // Le tampon central.
    if (fautive) {
        img.Rect(250, 130, 550, 190, {20, 20, 28});
        Ecrire(img, 270, 140, "FIGE", 10, {255, 80, 70});
    } else {
        img.Rect(190, 130, 610, 190, {20, 20, 28});
        Ecrire(img, 200, 140, "REPRISE", 8, {110, 230, 130});
    }

    // La frise des trames.
    img.Rect(0, 290, kLargeur, kHauteur, {20, 20, 28});
    for (const Trame &t : journal) {
        const int x = 20 + (t.numero - 1) * 38;
        Couleur c = {70, 190, 90};                 // rendue
        if (!t.debut) c = {220, 60, 60};           // bloquee a l'attente
        else if (!t.rend) c = {240, 160, 40};      // pause
        img.Rect(x, 308, x + 36, 334, c);
        Ecrire(img, x + (t.numero < 10 ? 13 : 7), 294, std::to_string(t.numero), 2, {255, 255, 255});
        Ecrire(img, x + 13, 338, t.fin ? "1" : "0", 2, t.fin ? Couleur{200, 200, 200} : Couleur{255, 120, 100});
    }
    Ecrire(img, 8, 354, "VERT = RENDUE   ORANGE = PAUSE (SHOULDRENDER FAUX)   ROUGE = BLOQUEE A L ATTENTE", 2,
           {255, 255, 255});
    Ecrire(img, 8, 370, "CHIFFRE SOUS LA CASE = FIN DE TRAME (1 APPELEE, 0 SAUTEE)", 2, {255, 255, 255});
    return img;
}

}  // namespace

int main(int argc, char **argv) {
    const bool fautive = argc > 1 && std::strcmp(argv[1], "fautive") == 0;
    const char *fichierJournal = argc > 2 ? argv[2] : "-";
    const char *fichierPng = argc > 3 ? argv[3] : "-";

    const std::vector<Trame> journal = Executer(fautive);

    FILE *sortie = std::strcmp(fichierJournal, "-") != 0 ? std::fopen(fichierJournal, "w") : nullptr;
    if (std::strcmp(fichierJournal, "-") != 0 && !sortie) {
        std::printf("impossible d'ecrire %s\n", fichierJournal);
        return 1;
    }
    int sansFin = 0, premiereSansFin = 0;
    for (const Trame &t : journal) {
        char ligne[96];
        std::snprintf(ligne, sizeof ligne, "trame : %d, rend : %d, debut : %d, fin : %d", t.numero, t.rend ? 1 : 0,
                      t.debut ? 1 : 0, t.fin ? 1 : 0);
        std::printf("%s\n", ligne);
        if (sortie) std::fprintf(sortie, "%s\n", ligne);
        if (!t.fin) {
            ++sansFin;
            if (premiereSansFin == 0) premiereSansFin = t.numero;
        }
    }
    if (sortie) std::fclose(sortie);

    std::printf("version %s : %d trame(s) sans fin, la premiere est la trame %d\n", fautive ? "fautive" : "juste",
                sansFin, premiereSansFin);

    if (std::strcmp(fichierPng, "-") != 0) {
        if (!EcrirePng(Capture(journal, fautive), fichierPng)) {
            std::printf("impossible d'ecrire %s\n", fichierPng);
            return 1;
        }
        std::printf("capture -> %s\n", fichierPng);
    }
    return 0;
}
