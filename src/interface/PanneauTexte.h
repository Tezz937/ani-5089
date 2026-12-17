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
		const float32 pas = (H * 0.86f) / (float32)nLignes;  // hauteur de ligne en pixels
		const float32 taille = pas * 0.80f;                   // taille des lettres
		for (int32 i = 0; i < nLignes; ++i) {
			texte->DrawText({ r.x + L * 0.05f, r.y + H * 0.07f + (float32)i * pas }, lignes[i], police, taille,
							0xFFFFFFFF);
		}
		return true;
	}

} // namespace salle
