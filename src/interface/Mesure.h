// Mesure du cout d'une image (jalon 4) : on chronometre, image par image, le temps CPU passe a dessiner
// la salle et le panneau pour les yeux, puis on resume (moyenne, mediane, 95e centile, maximum) et on
// ajoute UNE ligne au fichier mesures-s4.txt. Rien n'est devine : chaque chiffre vient d'une horloge
// (std::chrono::steady_clock) lue sur la machine qui execute le programme.
#pragma once

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

namespace salle {

	class Chrono {
	public:
		void Debut() { mDebut = Horloge::now(); }
		// Microsecondes ecoulees depuis Debut().
		double Fin() const {
			return std::chrono::duration<double, std::micro>(Horloge::now() - mDebut).count();
		}

	private:
		using Horloge = std::chrono::steady_clock;
		Horloge::time_point mDebut{};
	};

	class Releve {
	public:
		void Ajouter(double us) { mValeurs.push_back(us); }
		size_t Taille() const { return mValeurs.size(); }

		double Moyenne() const {
			if (mValeurs.empty()) return 0.0;
			double s = 0.0;
			for (double v : mValeurs) s += v;
			return s / (double)mValeurs.size();
		}
		double Centile(double p) const {  // p entre 0 et 1, sur les valeurs triees
			if (mValeurs.empty()) return 0.0;
			std::vector<double> t = mValeurs;
			std::sort(t.begin(), t.end());
			size_t i = (size_t)(p * (double)(t.size() - 1) + 0.5);
			return t[i];
		}
		double Max() const { return Centile(1.0); }

	private:
		std::vector<double> mValeurs;
	};

	// Ajoute une ligne au fichier de mesures. Les 'ignorees' premieres images (chauffe : shaders, caches)
	// ne sont pas comptees : elles sont retirees avant l'appel.
	inline bool EcrireLigne(const char *chemin, const char *mode, const char *code, const char *api,
							const Releve &dessin, const Releve &image, size_t ignorees) {
		FILE *f = std::fopen(chemin, "a");
		if (!f) return false;
		std::fprintf(f,
					 "mode : %s, code : %s, api : %s, images : %zu (apres %zu de chauffe), "
					 "dessin moyen : %.1f us, mediane : %.1f us, p95 : %.1f us, max : %.1f us, "
					 "image moyenne : %.1f us\n",
					 mode, code, api, dessin.Taille(), ignorees, dessin.Moyenne(), dessin.Centile(0.5),
					 dessin.Centile(0.95), dessin.Max(), image.Moyenne());
		std::fclose(f);
		return true;
	}

} // namespace salle
