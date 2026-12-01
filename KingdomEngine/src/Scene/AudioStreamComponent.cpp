#include "KingdomEngine/Scene/AudioStreamComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"

#include <SDL/SDL_mixer.h>

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace KE
{
	namespace
	{
		AudioStreamComponent* activeMusicStream = nullptr;
		constexpr int MaxSoundEffectChannels = 32;
	}

	AudioStreamComponent::AudioStreamComponent(GameObject* gameObject)
		: Component(gameObject)
		, playbackMode(AudioPlaybackMode::Music)
		, music(nullptr)
		, soundEffect(nullptr)
		, autoPlay(true)
		, looping(true)
		, startAttempted(false)
		, isPlaying(false)
		, volume(100.0f)
	{
	}

	AudioStreamComponent::~AudioStreamComponent()
	{
		Stop();
		ReleaseAudio();
	}

	void AudioStreamComponent::SetAudioPath(const std::string& value)
	{
		if (audioPath == value)
			return;

		Stop();
		ReleaseAudio();
		audioPath = value;
		startAttempted = false;
		MarkDirty();
	}

	void AudioStreamComponent::SetPlaybackMode(AudioPlaybackMode value)
	{
		if (value != AudioPlaybackMode::Music &&
			value != AudioPlaybackMode::SoundEffect)
		{
			LOG_WARN("Ignoring invalid AudioStream playback mode");
			return;
		}
		if (playbackMode == value)
			return;

		Stop();
		ReleaseAudio();
		playbackMode = value;
		startAttempted = false;
		MarkDirty();
	}

	void AudioStreamComponent::SetLooping(bool value)
	{
		if (looping == value)
			return;

		looping = value;
		MarkDirty();
	}

	void AudioStreamComponent::SetAutoPlay(bool value)
	{
		if (autoPlay == value)
			return;

		autoPlay = value;
		if (autoPlay && !IsPlaying())
			startAttempted = false;
		MarkDirty();
	}

	bool AudioStreamComponent::IsPlaying() const
	{
		if (playbackMode == AudioPlaybackMode::Music)
			return activeMusicStream == this && Mix_PlayingMusic() != 0;

		return std::any_of(
			soundEffectChannels.begin(),
			soundEffectChannels.end(),
			[this](int channel)
			{
				return Mix_Playing(channel) != 0 && Mix_GetChunk(channel) == soundEffect;
			});
	}

	void AudioStreamComponent::SetVolume(float value)
	{
		if (!std::isfinite(value) || value < 0.0f || value > 100.0f)
		{
			LOG_WARN("AudioStream volume must be between 0% and 100%");
			return;
		}
		if (volume == value)
			return;

		volume = value;
		const int mixerVolume = static_cast<int>(
			std::lround(volume * 0.01f * MIX_MAX_VOLUME));
		if (playbackMode == AudioPlaybackMode::Music && activeMusicStream == this)
			Mix_VolumeMusic(mixerVolume);
		else if (playbackMode == AudioPlaybackMode::SoundEffect && soundEffect)
		{
			for (int channel : soundEffectChannels)
			{
				if (Mix_Playing(channel) != 0 && Mix_GetChunk(channel) == soundEffect)
					Mix_Volume(channel, mixerVolume);
			}
		}
		MarkDirty();
	}

	void AudioStreamComponent::SetEnabled(bool value)
	{
		if (IsEnabled() == value)
			return;

		if (!value)
			Stop();
		Component::SetEnabled(value);
		if (value)
			startAttempted = false;
	}

	void AudioStreamComponent::Update(float)
	{
		if (!startAttempted)
		{
			startAttempted = true;
			if (autoPlay && !audioPath.empty())
				Play();
		}

		if (playbackMode == AudioPlaybackMode::Music &&
			activeMusicStream == this && Mix_PlayingMusic() == 0)
		{
			activeMusicStream = nullptr;
			isPlaying = false;
		}
		else if (playbackMode == AudioPlaybackMode::SoundEffect)
		{
			soundEffectChannels.erase(
				std::remove_if(
					soundEffectChannels.begin(),
					soundEffectChannels.end(),
					[this](int channel)
					{
						return Mix_Playing(channel) == 0 ||
							Mix_GetChunk(channel) != soundEffect;
					}),
				soundEffectChannels.end());
			isPlaying = !soundEffectChannels.empty();
		}
	}

	bool AudioStreamComponent::Play()
	{
		startAttempted = true;
		if (audioPath.empty())
			return false;

		int frequency = 0;
		Uint16 format = 0;
		int channels = 0;
		if (Mix_QuerySpec(&frequency, &format, &channels) == 0)
		{
			LOG_ERROR("Cannot play AudioStream because SDL_mixer has no open audio device");
			return false;
		}

		const std::string resolvedPath = ResolveAudioPath();
		if (resolvedPath.empty())
			return false;

		if (playbackMode == AudioPlaybackMode::Music)
		{
			if (!LoadMusic(resolvedPath))
				return false;

			if (activeMusicStream)
			{
				Mix_HaltMusic();
				activeMusicStream->isPlaying = false;
				activeMusicStream = nullptr;
			}

			Mix_VolumeMusic(static_cast<int>(
				std::lround(volume * 0.01f * MIX_MAX_VOLUME)));
			if (Mix_PlayMusic(music, looping ? -1 : 0) != 0)
			{
				LOG_ERROR("Could not play AudioStream '" + resolvedPath + "': " + Mix_GetError());
				isPlaying = false;
				return false;
			}

			activeMusicStream = this;
			isPlaying = true;
			return true;
		}

		if (!LoadSoundEffect(resolvedPath))
			return false;

		if (Mix_AllocateChannels(-1) < MaxSoundEffectChannels &&
			Mix_AllocateChannels(MaxSoundEffectChannels) < MaxSoundEffectChannels)
		{
			LOG_ERROR("Could not allocate SDL_mixer channels for AudioStream sound effects");
			return false;
		}

		const int channel = Mix_PlayChannel(-1, soundEffect, looping ? -1 : 0);
		if (channel < 0)
		{
			LOG_ERROR("Could not play AudioStream sound effect '" +
				resolvedPath + "': " + Mix_GetError());
			return false;
		}

		Mix_Volume(channel, static_cast<int>(
			std::lround(volume * 0.01f * MIX_MAX_VOLUME)));
		soundEffectChannels.erase(
			std::remove(soundEffectChannels.begin(), soundEffectChannels.end(), channel),
			soundEffectChannels.end());
		soundEffectChannels.push_back(channel);
		isPlaying = true;
		return true;
	}

	void AudioStreamComponent::Stop()
	{
		if (playbackMode == AudioPlaybackMode::Music && activeMusicStream == this)
		{
			Mix_HaltMusic();
			activeMusicStream = nullptr;
		}
		if (playbackMode == AudioPlaybackMode::SoundEffect && soundEffect)
		{
			for (int channel : soundEffectChannels)
			{
				if (Mix_Playing(channel) != 0 && Mix_GetChunk(channel) == soundEffect)
					Mix_HaltChannel(channel);
			}
		}
		soundEffectChannels.clear();
		isPlaying = false;
		startAttempted = true;
	}

	std::string AudioStreamComponent::ResolveAudioPath() const
	{
		std::filesystem::path resolvedPath(audioPath);
		if (resolvedPath.is_relative())
		{
			const GameObject* gameObject = GetGameObject();
			const Scene* scene = gameObject ? gameObject->GetScene() : nullptr;
			if (scene && !scene->GetAssetRoot().empty())
				resolvedPath = scene->GetAssetRoot() / resolvedPath;
			else
			{
				std::error_code error;
				resolvedPath = std::filesystem::absolute(resolvedPath, error);
				if (error)
				{
					LOG_ERROR("Could not resolve AudioStream path: " + error.message());
					return {};
				}
			}
		}

		return resolvedPath.lexically_normal().u8string();
	}

	bool AudioStreamComponent::LoadMusic(const std::string& resolvedPath)
	{
		if (music && resolvedAudioPath == resolvedPath)
			return true;

		ReleaseAudio();
		music = Mix_LoadMUS(resolvedPath.c_str());
		if (!music)
		{
			LOG_ERROR("Could not load AudioStream '" + resolvedPath + "': " + Mix_GetError());
			return false;
		}

		resolvedAudioPath = resolvedPath;
		return true;
	}

	bool AudioStreamComponent::LoadSoundEffect(const std::string& resolvedPath)
	{
		if (soundEffect && resolvedAudioPath == resolvedPath)
			return true;

		ReleaseAudio();
		soundEffect = Mix_LoadWAV(resolvedPath.c_str());
		if (!soundEffect)
		{
			LOG_ERROR("Could not load AudioStream sound effect '" +
				resolvedPath + "': " + Mix_GetError());
			return false;
		}

		resolvedAudioPath = resolvedPath;
		return true;
	}

	void AudioStreamComponent::ReleaseAudio()
	{
		Stop();
		if (music)
			Mix_FreeMusic(music);
		if (soundEffect)
			Mix_FreeChunk(soundEffect);
		music = nullptr;
		soundEffect = nullptr;
		resolvedAudioPath.clear();
	}
}
