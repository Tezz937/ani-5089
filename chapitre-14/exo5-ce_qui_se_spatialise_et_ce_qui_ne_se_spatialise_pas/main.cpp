#include <iostream>
#include <string>

int main() {
    long long salle = 0;
    int n = 0;
    std::cin >> salle >> n;
    int fautes = 0;
    int correctes = 0;
    for (int i = 0; i < n; ++i) {
        std::string son;
        int spatialise = 0;
        long long portee = 0;
        std::cin >> son >> spatialise >> portee;
        int doitEtre = -1;  // -1 : son inconnu
        if (son == "PORTE_QUI_GRINCE" || son == "PAS_DANS_LE_COULOIR" || son == "PLUIE") {
            doitEtre = 1;
        } else if (son == "MUSIQUE_AMBIANCE" || son == "CLIC_INTERFACE" || son == "VOIX_NARRATION") {
            doitEtre = 0;
        }
        std::string verdict;
        if (doitEtre < 0) {
            verdict = "INCONNU";
        } else if (doitEtre == 1 && spatialise == 0) {
            verdict = "A SPATIALISER";
            ++fautes;
        } else if (doitEtre == 0 && spatialise != 0) {
            verdict = "SPATIALISE A TORT";
            ++fautes;
        } else if (doitEtre == 1 && portee > 5 * salle) {
            verdict = "PORTEE TROP GRANDE";
            ++fautes;
        } else {
            verdict = "OK";
            ++correctes;
        }
        std::cout << son << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
