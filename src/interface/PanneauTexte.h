// Un panneau de texte ancre dans le monde, lisible : il est place a un endroit fixe de la salle, son
// cadre et ses lettres grossissent quand on s'approche et rapetissent quand on s'eloigne, et il se
// dessine dans chaque oeil avec sa propre projection (la parallaxe entre les deux yeux est donc
// celle d'un objet reel a cette distance).
// Limite assumee : le panneau fait toujours face a l'oeil (il ne pivote pas avec le monde), et il
// n'est dessine que s'il tient entierement dans la moitie de fenetre de l'oeil.
#pragma once

#include <cstdio>

#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"
#include "Vue.h"

#ifdef DrawText
#undef DrawText
#endif

namespace salle {

	struct PanneauTexte {
		NkVec3f centre;     // position dans le monde, en metres
		float32 largeurM;   // taille reelle du panneau, en metres
		float32 hauteurM;
	};

	// ---- Taille des lettres : calculee a partir de la distance de lecture (jalon 4) -----------------------
	// Regle du cours : une lettre lisible sous-tend environ un degre, soit une hauteur de distance / 57.
	// On part donc de la distance a laquelle la personne se tient (kDistanceLecture) et on en deduit la
	// hauteur reelle des lettres en metres ; la taille a l'ecran en decoule ensuite, a chaque image, de la
	// distance courante a l'oeil. (Avant : un coefficient de 0,8 fois le pas de ligne, sans distance.)
	constexpr float32 kDistanceLecture = 1.5f;   // m : ou se tient la personne devant le panneau
	constexpr float32 kDegre = 57.f;             // 1 / (angle d'un degre en radians), arrondi
	constexpr float32 kCapitaleParEm = 0.7f;     // hypothese : hauteur d'une majuscule = 0,7 x taille de police
	constexpr float32 kPasParEm = 1.3f;          // interligne = 1,3 x taille de police
	constexpr float32 kMargeM = 0.03f;           // marge du cadre, en metres

	inline float32 HauteurLettreM(float32 distanceM) { return distanceM / kDegre; }
	inline float32 TailleEmM() { return HauteurLettreM(kDistanceLecture) / kCapitaleParEm; }

	// Un panneau dont la hauteur est deduite du nombre de lignes et de la taille des lettres.
	inline PanneauTexte PanneauPourLignes(const NkVec3f &centre, float32 largeurM, int32 nLignes) {
		return { centre, largeurM, (float32)nLignes * TailleEmM() * kPasParEm + 2.f * kMargeM };
	}

	// Dessine le panneau pour un oeil. Rend faux s'il est derriere l'oeil ou ne tient pas dans la moitie.
	inline bool DessinerPanneau(NkRender2D *r2d, NkTextRenderer *texte, const nkxr::NkXrView &vue,
								const Moitie &p, const PanneauTexte &pan, const char *const *lignes,
								int32 nLignes) {
		const NkVec3f local = VersOeil(vue, pan.centre);
		if (local.z > -kProche) return false;
		const float32 profondeur = -local.z;
		const NkVec2f c = Projeter(vue, p, local);
		const float32 ppm = PixelsParMetre(vue, p, profondeur);
		const float32 L = pan.largeurM * ppm, H = pan.hauteurM * ppm;
		const NkRectF r = { c.x - L * 0.5f, c.y - H * 0.5f, L, H };
		if (r.x < p.x || r.y < p.y || r.x + L > p.x + p.l || r.y + H > p.y + p.h) return false;

		r2d->FillRoundRect(r, { 0.04f, 0.05f, 0.08f, 0.92f }, 6.f);
		r2d->DrawRect(r, { 0.95f, 0.80f, 0.30f, 1.f }, 2.f);

		if (texte == nullptr || nLignes <= 0) return true;
		const NkFontHandle police = texte->GetDefaultFont();
		const float32 taille = TailleEmM() * ppm;     // taille de police en pixels, depuis la distance de lecture
		const float32 pas = taille * kPasParEm;        // interligne en pixels
		const float32 marge = kMargeM * ppm;
		for (int32 i = 0; i < nLignes; ++i) {
			texte->DrawText({ r.x + marge, r.y + marge + (float32)i * pas }, lignes[i], police, taille, 0xFFFFFFFF);
		}
		return true;
	}

} // namespace salle
