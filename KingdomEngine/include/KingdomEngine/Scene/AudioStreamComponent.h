#pragma once

#include "KingdomEngine/Scene/Component.h"

#include <string>
#include <vector>

struct Mix_Chunk;
struct Mix_Music;

namespace KE
{
	enum class AudioPlaybackMode
	{
		Music,
		SoundEffect
	};

	class AudioStreamComponent : public Component
	{
	public:
		explicit AudioStreamComponent(GameObject* gameObject);
		~AudioStreamComponent() override;

		const std::string& GetAudioPath() const { return audioPath; }
		void SetAudioPath(const std::string& value);
		AudioPlaybackMode GetPlaybackMode() const { return playbackMode; }
		void SetPlaybackMode(AudioPlaybackMode value);
		bool IsAutoPlay() const { return autoPlay; }
		void SetAutoPlay(bool value);
		bool IsLooping() const { return looping; }
		void SetLooping(bool value);
		float GetVolume() const { return volume; }
		void SetVolume(float value);
		bool IsPlaying() const;

		void SetEnabled(bool value) override;
		void Update(float deltaTime) override;
		bool Play();
		void Stop();

	private:
		std::string ResolveAudioPath() const;
		bool LoadMusic(const std::string& resolvedPath);
		bool LoadSoundEffect(const std::string& resolvedPath);
		void ReleaseAudio();

		std::string audioPath;
		std::string resolvedAudioPath;
		AudioPlaybackMode playbackMode;
		Mix_Music* music;
		Mix_Chunk* soundEffect;
		std::vector<int> soundEffectChannels;
		bool autoPlay;
		bool looping;
		bool startAttempted;
		bool isPlaying;
		float volume;
	};
}
