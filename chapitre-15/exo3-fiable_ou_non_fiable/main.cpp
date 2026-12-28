// Verifie que chaque donnee part par le bon canal : etat continu -> non fiable, evenement -> fiable.
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    int fautes = 0, correctes = 0;
    for (int i = 0; i < n; ++i) {
        std::string donnee, canal;
        std::cin >> donnee >> canal;
        std::string nature = "INCONNUE";
        if (donnee == "POSE_TETE" || donnee == "POSE_MAINS") nature = "ETAT";
        else if (donnee == "OBJET_PRIS" || donnee == "MUR_POSE" || donnee == "ARRIVEE") nature = "EVENEMENT";

        std::string verdict;
        if (nature == "INCONNUE") {
            verdict = "INCONNU";
        } else if (nature == "ETAT" && canal == "FIABLE") {
            verdict = "TROP CHER";
            ++fautes;
        } else if (nature == "EVENEMENT" && canal == "NON_FIABLE") {
            verdict = "PERDU UN JOUR";
            ++fautes;
        } else {
            verdict = "OK";
            ++correctes;
        }
        std::cout << donnee << ' ' << nature << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
