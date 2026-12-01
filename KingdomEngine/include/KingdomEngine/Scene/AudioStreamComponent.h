#pragma once

#include "KingdomEngine/Scene/Component.h"

#include <string>

struct Mix_Music;

namespace KE
{
	class AudioStreamComponent : public Component
	{
	public:
		explicit AudioStreamComponent(GameObject* gameObject);
		~AudioStreamComponent() override;

		const std::string& GetAudioPath() const { return audioPath; }
		void SetAudioPath(const std::string& value);
		bool IsAutoPlay() const { return autoPlay; }
		void SetAutoPlay(bool value);
		bool IsLooping() const { return looping; }
		void SetLooping(bool value);
		float GetVolume() const { return volume; }
		void SetVolume(float value);
		bool IsPlaying() const { return isPlaying; }

		void SetEnabled(bool value) override;
		void Update(float deltaTime) override;
		bool Play();
		void Stop();

	private:
		std::string ResolveAudioPath() const;
		bool LoadMusic(const std::string& resolvedPath);
		void ReleaseMusic();

		std::string audioPath;
		std::string resolvedAudioPath;
		Mix_Music* music;
		bool autoPlay;
		bool looping;
		bool startAttempted;
		bool isPlaying;
		float volume;
	};
}
