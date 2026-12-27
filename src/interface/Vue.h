// Projection d'un point du monde dans la moitie de fenetre d'un oeil.
// Adapte de l'exemple MonProjetVR du kit R3D 1.1.0 (voir CREDITS.md) : VersOeil, Projeter,
// CouperAuPanneau et Segment viennent de cet exemple ; PixelsParMetre est de nous.
#pragma once

#include "NKMath/NkFunctions.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKXR/NKXR.h"

namespace salle {

	using namespace nkentseu;
	using namespace nkentseu::renderer;
	namespace nkxr = nkentseu::xr;

	// La moitie de fenetre d'un oeil, en pixels.
	struct Moitie {
		float32 x, y, l, h;
	};

	// Un point plus pres de l'oeil que 5 cm n'est pas projete.
	constexpr float32 kProche = 0.05f;

	// Un point du monde dans le repere de l'oeil (OpenXR : l'oeil regarde vers -Z, Y vers le haut).
	inline NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
		return vue.orientation.Conjugate() * (monde - vue.position);
	}

	// Projette un point du repere de l'oeil (devant lui : z <= -kProche) dans la moitie de fenetre.
	inline NkVec2f Projeter(const nkxr::NkXrView &vue, const Moitie &p, const NkVec3f &local) {
		const float32 tx = local.x / -local.z;
		const float32 ty = local.y / -local.z;
		const float32 gauche = math::NkTan(vue.fov.angleLeft), droite = math::NkTan(vue.fov.angleRight);
		const float32 haut = math::NkTan(vue.fov.angleUp), bas = math::NkTan(vue.fov.angleDown);
		const float32 u = (tx - gauche) / (droite - gauche);
		const float32 v = (haut - ty) / (haut - bas);
		return { p.x + u * p.l, p.y + v * p.h };
	}

	// Combien de pixels fait un metre, perpendiculairement a l'axe de l'oeil, a la profondeur donnee.
	inline float32 PixelsParMetre(const nkxr::NkXrView &vue, const Moitie &p, float32 profondeur) {
		const float32 largeurTan = math::NkTan(vue.fov.angleRight) - math::NkTan(vue.fov.angleLeft);
		return p.l / (largeurTan * profondeur);
	}

	// Garde la partie d'un segment d'ecran qui tombe dans la moitie (Liang-Barsky).
	inline bool CouperAuPanneau(const Moitie &p, NkVec2f &a, NkVec2f &b) {
		const float32 dx = b.x - a.x, dy = b.y - a.y;
		const float32 pk[4] = { -dx, dx, -dy, dy };
		const float32 qk[4] = { a.x - p.x, p.x + p.l - a.x, a.y - p.y, p.y + p.h - a.y };
		float32 t0 = 0.f, t1 = 1.f;
		for (int32 i = 0; i < 4; ++i) {
			if (pk[i] == 0.f) {
				if (qk[i] < 0.f) return false;
				continue;
			}
			const float32 t = qk[i] / pk[i];
			if (pk[i] < 0.f) { if (t > t1) return false; if (t > t0) t0 = t; }
			else { if (t < t0) return false; if (t < t1) t1 = t; }
		}
		const NkVec2f debut = { a.x + dx * t0, a.y + dy * t0 };
		b = { a.x + dx * t1, a.y + dy * t1 };
		a = debut;
		return true;
	}

	// Un segment du monde : la partie derriere le plan proche est coupee, puis le segment est trace.
	inline void Segment(NkRender2D *r2d, const nkxr::NkXrView &vue, const Moitie &p, const NkVec3f &a,
						const NkVec3f &b, const NkVec4f &couleur, float32 epaisseur = 2.f) {
		NkVec3f la = VersOeil(vue, a), lb = VersOeil(vue, b);
		const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
		if (!aDevant && !bDevant) return;
		if (!aDevant || !bDevant) {
			const float32 t = (-kProche - la.z) / (lb.z - la.z);
			const NkVec3f coupe = { la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche };
			if (!aDevant) la = coupe; else lb = coupe;
		}
		NkVec2f ea = Projeter(vue, p, la), eb = Projeter(vue, p, lb);
		if (CouperAuPanneau(p, ea, eb)) r2d->DrawLine(ea, eb, couleur, epaisseur);
	}

	// ---- Version optimisee (jalon 4) -----------------------------------------------------------
	// Ce que fait la version de base, image apres image, pour chaque segment et chaque oeil : quatre
	// tangentes recalculees a CHAQUE projection, et un sommet partage (cube : 3 aretes par sommet) projete
	// autant de fois qu'il a d'aretes. Ici : les tangentes et la rotation sont calculees UNE fois par oeil et
	// par image, et chaque sommet du cube et de la porte est amene dans le repere de l'oeil UNE seule fois.
	struct OeilPrepare {
		NkVec3f position;
		nkentseu::math::NkQuatf inverse;  // conjuguee de l'orientation
		float32 gauche, haut, invLargeur, invHauteur;
	};

	inline OeilPrepare PreparerOeil(const nkxr::NkXrView &vue) {
		OeilPrepare o;
		o.position = vue.position;
		o.inverse = vue.orientation.Conjugate();
		const float32 g = math::NkTan(vue.fov.angleLeft), d = math::NkTan(vue.fov.angleRight);
		const float32 h = math::NkTan(vue.fov.angleUp), b = math::NkTan(vue.fov.angleDown);
		o.gauche = g;
		o.haut = h;
		o.invLargeur = 1.f / (d - g);
		o.invHauteur = 1.f / (h - b);
		return o;
	}

	inline NkVec3f VersOeilP(const OeilPrepare &o, const NkVec3f &monde) { return o.inverse * (monde - o.position); }

	// Meme resultat que Segment(), a partir de deux points DEJA dans le repere de l'oeil.
	inline void SegmentLocal(NkRender2D *r2d, const OeilPrepare &o, const Moitie &p, NkVec3f la, NkVec3f lb,
							 const NkVec4f &couleur, float32 epaisseur = 2.f) {
		const bool aDevant = la.z <= -kProche, bDevant = lb.z <= -kProche;
		if (!aDevant && !bDevant) return;
		if (!aDevant || !bDevant) {
			const float32 t = (-kProche - la.z) / (lb.z - la.z);
			const NkVec3f coupe = { la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche };
			if (!aDevant) la = coupe; else lb = coupe;
		}
		const float32 ia = 1.f / -la.z, ib = 1.f / -lb.z;
		NkVec2f ea = { p.x + ((la.x * ia - o.gauche) * o.invLargeur) * p.l,
					   p.y + ((o.haut - la.y * ia) * o.invHauteur) * p.h };
		NkVec2f eb = { p.x + ((lb.x * ib - o.gauche) * o.invLargeur) * p.l,
					   p.y + ((o.haut - lb.y * ib) * o.invHauteur) * p.h };
		if (CouperAuPanneau(p, ea, eb)) r2d->DrawLine(ea, eb, couleur, epaisseur);
	}

} // namespace salle
