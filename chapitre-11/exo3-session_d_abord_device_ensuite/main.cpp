// Exo 3 : ordre d'initialisation session -> exigences -> device -> liaison.
#include <iostream>
#include <string>

int main() {
    int n = 0;
    std::cin >> n;
    bool session = false, exigences = false, device = false, complet = false;
    int fautes = 0;
    int repli = 0;
    for (int i = 1; i <= n; ++i) {
        std::string geste;
        std::cin >> geste;
        std::string verdict = "OK";
        if (geste == "SESSION") {
            if (session) verdict = "DEJA CREEE";
            else session = true;
        } else if (geste == "EXIGENCES") {
            if (!session) verdict = "PAS DE SESSION";
            else exigences = true;
        } else if (geste == "DEVICE") {
            if (device) {
                verdict = "DEJA CREE";
            } else if (!session) {
                verdict = "SANS SESSION";  // aucun peripherique n'est cree
            } else if (!exigences) {
                device = true;  // cree, mais incomplet : la seule faute qui change l'etat
                complet = false;
                verdict = "EXIGENCES IGNOREES";
            } else {
                device = true;
                complet = true;
            }
        } else if (geste == "LIER") {
            if (!device) {
                verdict = "PAS DE DEVICE";
            } else if (!complet) {
                verdict = "LIAISON ECHOUE";
                repli = 1;  // reste a 1 meme si une liaison plus tard reussit
            }
        }
        if (verdict != "OK") ++fautes;
        std::cout << i << ' ' << geste << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "REPLI " << repli << '\n';
    return 0;
}
