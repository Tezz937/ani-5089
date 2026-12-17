// Un son place dans la salle : une alarme (onde carree a 880 Hz, rythmee) jouee en boucle a la
// position de la porte de sortie, spatialisee en HRTF par le moteur audio du kit. L'auditeur suit la
// tete de la simulation : on entend l'alarme glisser quand on tourne la tete.
#pragma once

#include "NKAudio/NkAudio.h"
#include "NKLogger/NkLog.h"
#include "NKXR/NKXR.h"

namespace salle {

	using namespace nkentseu;
	using nkentseu::math::NkVec3f;
	namespace nkxr = nkentseu::xr;

	class SonPlace {
	public:
		~SonPlace() { Arreter(); }

		// Demarre l'alarme a la position donnee. Rend faux si le moteur audio ne s'est pas initialise
		// (le programme continue alors sans son).
		bool Demarrer(const NkVec3f &position) {
			audio::AudioEngineConfig cfg;
			cfg.enableHrtf = true;
			cfg.enableDoppler = false;
			audio::AudioEngine &moteur = audio::AudioEngine::Instance();
			if (!moteur.Initialize(cfg)) {
				logger.Errorf("[SonPlace] le moteur audio ne s'est pas initialise\n");
				return false;
			}
			mMoteurOk = true;
			if (!moteur.GenerateSyntheticHrtf()) {
				logger.Errorf("[SonPlace] pas de HRTF : le son sera place sans spatialisation fine\n");
			}
			// 0,5 s a 880 Hz dont la seconde moitie est mise a zero : un bip puis un silence, en boucle.
			// Une alarme se reconnait a son rythme.
			mSample = audio::AudioGenerator::GenerateTone(880.f, 0.5f, audio::WaveformType::SQUARE,
														  audio::AUDIO_DEFAULT_SAMPLE_RATE, 0.4f);
			if (!mSample.IsValid()) {
				logger.Errorf("[SonPlace] l'echantillon n'a pas pu etre genere\n");
				return false;
			}
			for (usize i = mSample.GetSampleCount() / 2; i < mSample.GetSampleCount(); ++i) mSample.data[i] = 0.f;
			audio::VoiceParams v;
			v.looping = true;
			v.bus = "SFX";
			v.source3d.position[0] = position.x;
			v.source3d.position[1] = position.y;
			v.source3d.position[2] = position.z;
			v.source3d.positional = true;
			v.source3d.useHrtf = moteur.IsHrtfLoaded();
			v.source3d.minDistance = 1.0f;
			v.source3d.maxDistance = 20.0f;
			mVoix = moteur.Play(mSample, v);
			if (!mVoix.IsValid()) {
				logger.Errorf("[SonPlace] la voix n'a pas pu demarrer\n");
				return false;
			}
			logger.Infof("[SonPlace] alarme en place a (%.2f ; %.2f ; %.2f), HRTF %s\n", position.x, position.y,
						 position.z, moteur.IsHrtfLoaded() ? "oui" : "non");
			return true;
		}

		// L'auditeur : au milieu des deux yeux, et regardant comme l'oeil gauche.
		void MettreAJourAuditeur(const nkxr::NkXrView *vues) {
			if (!mMoteurOk) return;
			const NkVec3f pos = (vues[0].position + vues[1].position) * 0.5f;
			const NkVec3f avant = vues[0].orientation * NkVec3f(0.f, 0.f, -1.f);
			const NkVec3f haut = vues[0].orientation * NkVec3f(0.f, 1.f, 0.f);
			audio::AudioEngine &m = audio::AudioEngine::Instance();
			m.SetListenerPosition(pos.x, pos.y, pos.z);
			m.SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);
		}

		void Arreter() {
			if (!mMoteurOk) return;
			audio::AudioEngine &m = audio::AudioEngine::Instance();
			if (mVoix.IsValid()) m.Stop(mVoix);
			m.Shutdown();
			if (mSample.IsValid()) audio::AudioLoader::Free(mSample);
			mVoix = audio::AUDIO_HANDLE_INVALID;
			mMoteurOk = false;
		}

	private:
		audio::AudioSample mSample;
		audio::AudioHandle mVoix = audio::AUDIO_HANDLE_INVALID;
		bool mMoteurOk = false;
	};

} // namespace salle
