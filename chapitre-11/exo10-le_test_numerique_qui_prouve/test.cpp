// Exercice 10 : le test numerique qui prouve.
//
// Un test SANS TETE : il cree une session sans fenetre, pose une pose de tete scriptee,
// avance de dix trames et releve, a chaque trame, quatre valeurs entieres :
//   instant : l'instant d'affichage predit, en microsecondes
//   image   : l'index de l'image de la chaine d'echange
//   x, y    : deux composantes de la pose de l'oeil gauche, en millimetres (milliemes de metre)
//
// Deux configurations du meme banc, lancees dans deux executions separees :
//   sim       : le simulateur, pose et temps calcules en double precision
//   logiciel  : le meme simulateur en rendu logiciel, pose et temps calcules en float 32 bits
//
// Limite : il n'y a ni casque ni runtime reel ici. Les deux configurations sont deux
// chemins de calcul du meme banc, pas deux backends.
//
// Usage :
//   test sim                            ecrit les dix lignes du releve sur la sortie
//   test logiciel                       idem, avec la seconde configuration
//   test comparer sim.txt autre.txt     lit les deux releves et ecrit les ecarts

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

const int kTrames = 10;
const int kImagesChaine = 3;      // taille de la chaine d'echange
const long kHertz = 72;           // cadence d'affichage
const double kEcartOeilMm = 32.0; // la moitie de l'ecart interpupillaire (64 mm)
const double kPi = 3.14159265358979323846;

enum class Config { Sim, Logiciel };

struct DescSession {
    Config config;
    bool sansFenetre;  // vrai : aucune fenetre n'est creee, jamais
};

struct EtatTrame {
    long long instant;  // microsecondes
    int image;
    long x, y;  // millimetres
};

// La session : pas de fenetre, pas de carte graphique. Elle ne sait que predire un instant,
// donner un index d'image et localiser l'oeil gauche pour une pose de tete scriptee.
class Session {
public:
    explicit Session(const DescSession &desc) : desc_(desc) {}

    // La pose scriptee : la tete tourne de 1,5 degre par trame et se balance de haut en bas.
    // Elle ne depend que du numero de trame : aucun hasard, aucune horloge.
    EtatTrame Avancer(int trame) const {
        EtatTrame e;
        e.image = trame % kImagesChaine;
        if (desc_.config == Config::Sim) {
            e.instant = (long long)trame * 1000000LL / kHertz;
            const double lacet = 1.5 * trame * kPi / 180.0;
            const double hauteur = 1700.0 + 10.0 * std::sin(0.5 * trame);
            e.x = std::lround(-kEcartOeilMm * std::cos(lacet));
            e.y = std::lround(hauteur);
        } else {
            const float periode = 1000000.0f / (float)kHertz;
            e.instant = (long long)((float)trame * periode);
            const float lacet = 1.5f * (float)trame * 3.14159265f / 180.0f;
            const float hauteur = 1700.0f + 10.0f * std::sin(0.5f * (float)trame);
            e.x = std::lround(-(float)kEcartOeilMm * std::cos(lacet));
            e.y = std::lround(hauteur);
        }
        return e;
    }

private:
    DescSession desc_;
};

int Lancer(Config config) {
    DescSession desc;
    desc.config = config;
    desc.sansFenetre = true;
    if (!desc.sansFenetre) return 1;  // ce test ne cree jamais de fenetre
    Session session(desc);
    for (int trame = 1; trame <= kTrames; ++trame) {
        const EtatTrame e = session.Avancer(trame);
        std::printf("trame : %d, instant : %lld, image : %d, x : %ld, y : %ld\n", trame, e.instant, e.image, e.x, e.y);
    }
    return 0;
}

struct Ligne {
    int trame;
    long long instant, image, x, y;
};

bool Lire(const char *chemin, Ligne lignes[kTrames]) {
    FILE *f = std::fopen(chemin, "r");
    if (!f) return false;
    int n = 0;
    char buf[256];
    while (std::fgets(buf, sizeof buf, f) && n < kTrames) {
        Ligne &l = lignes[n];
        if (std::sscanf(buf, "trame : %d, instant : %lld, image : %lld, x : %lld, y : %lld", &l.trame, &l.instant,
                        &l.image, &l.x, &l.y) != 5)
            break;
        ++n;
    }
    std::fclose(f);
    return n == kTrames;
}

long long Abs(long long v) { return v < 0 ? -v : v; }

int Comparer(const char *cheminA, const char *cheminB) {
    Ligne a[kTrames], b[kTrames];
    if (!Lire(cheminA, a) || !Lire(cheminB, b)) {
        std::fprintf(stderr, "releves illisibles ou incomplets\n");
        return 1;
    }
    for (int i = 0; i < kTrames; ++i) {
        if (a[i].trame != b[i].trame) {
            std::fprintf(stderr, "les trames ne correspondent pas\n");
            return 1;
        }
        std::printf("trame : %d, ecart instant : %lld, ecart image : %lld, ecart x : %lld, ecart y : %lld\n", a[i].trame,
                    Abs(a[i].instant - b[i].instant), Abs(a[i].image - b[i].image), Abs(a[i].x - b[i].x),
                    Abs(a[i].y - b[i].y));
    }
    return 0;
}

}  // namespace

int main(int argc, char **argv) {
    if (argc == 2 && std::strcmp(argv[1], "sim") == 0) return Lancer(Config::Sim);
    if (argc == 2 && std::strcmp(argv[1], "logiciel") == 0) return Lancer(Config::Logiciel);
    if (argc == 4 && std::strcmp(argv[1], "comparer") == 0) return Comparer(argv[2], argv[3]);
    std::fprintf(stderr, "usage : test sim | test logiciel | test comparer sim.txt autre.txt\n");
    return 2;
}
