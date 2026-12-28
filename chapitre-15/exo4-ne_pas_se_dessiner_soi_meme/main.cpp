// Compte les cubes a dessiner en ignorant ses propres paquets (sinon on voit l'interieur de sa propre tete).
#include <iostream>
#include <set>
#include <string>

int main() {
    std::string moi;
    int n = 0;
    std::cin >> moi >> n;
    std::set<std::string> participants;
    int mesPaquets = 0;
    for (int i = 0; i < n; ++i) {
        std::string expediteur;
        std::cin >> expediteur;
        if (expediteur == moi) {  // le filtre vient avant tout autre test
            ++mesPaquets;
            std::cout << expediteur << " MOI\n";
        } else if (participants.insert(expediteur).second) {
            std::cout << expediteur << " DESSINE\n";
        } else {
            std::cout << expediteur << " DEJA VU\n";
        }
    }
    const int nb = (int)participants.size();
    std::cout << "PARTICIPANTS " << nb << '\n';
    std::cout << "CUBES " << 3 * nb << '\n';  // une tete et deux mains par personne
    std::cout << "MES PAQUETS " << mesPaquets << '\n';
    return 0;
}
