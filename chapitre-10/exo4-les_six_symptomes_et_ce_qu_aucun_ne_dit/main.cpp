#include <iostream>
#include <string>

int main() {
    int nombreSymptomes = 0;
    if (!(std::cin >> nombreSymptomes)) {
        return 0;
    }

    int diagnostiques = 0;
    int inconnus = 0;

    for (int i = 0; i < nombreSymptomes; ++i) {
        std::string symptome;
        std::cin >> symptome;

        std::string cause;
        if (symptome == "BLOQUE_AU_WAIT") {
            cause = "FIN DE TRAME";
        } else if (symptome == "PAS_DE_REPRISE") {
            cause = "FIN SANS RENDU";
        } else if (symptome == "OEIL_NOIR") {
            cause = "CHAINE MANQUANTE";
        } else if (symptome == "TREMBLEMENT") {
            cause = "MAUVAIS INSTANT";
        } else if (symptome == "CORRECTION_DE_TRAVERS") {
            cause = "POSE FRAICHE";
        } else if (symptome == "SCENE_DECALEE") {
            cause = "MAUVAIS ESPACE";
        } else {
            cause = "INCONNU";
        }

        if (cause == "INCONNU") {
            ++inconnus;
        } else {
            ++diagnostiques;
        }
        std::cout << symptome << ' ' << cause << '\n';
    }

    std::cout << "DIAGNOSTIQUES " << diagnostiques << '\n';
    std::cout << "INCONNUS " << inconnus << '\n';
    return 0;
}
