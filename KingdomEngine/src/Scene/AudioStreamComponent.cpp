#include "KingdomEngine/Scene/AudioStreamComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"

#include <SDL/SDL_mixer.h>

#include <cmath>
#include <filesystem>

namespace KE
{
	namespace
	{
		AudioStreamComponent* activeAudioStream = nullptr;
	}

	AudioStreamComponent::AudioStreamComponent(GameObject* gameObject)
		: Component(gameObject)
		, music(nullptr)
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
		ReleaseMusic();
	}

	void AudioStreamComponent::SetAudioPath(const std::string& value)
	{
		if (audioPath == value)
			return;

		Stop();
		ReleaseMusic();
		audioPath = value;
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
		if (autoPlay && !isPlaying)
			startAttempted = false;
		MarkDirty();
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
		if (activeAudioStream == this)
			Mix_VolumeMusic(static_cast<int>(std::lround(volume * 0.01f * MIX_MAX_VOLUME)));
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

		if (activeAudioStream == this && Mix_PlayingMusic() == 0)
		{
			activeAudioStream = nullptr;
			isPlaying = false;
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
		if (resolvedPath.empty() || !LoadMusic(resolvedPath))
			return false;

		if (activeAudioStream)
		{
			Mix_HaltMusic();
			activeAudioStream->isPlaying = false;
			activeAudioStream = nullptr;
		}

		Mix_VolumeMusic(static_cast<int>(std::lround(volume * 0.01f * MIX_MAX_VOLUME)));
		if (Mix_PlayMusic(music, looping ? -1 : 0) != 0)
		{
			LOG_ERROR("Could not play AudioStream '" + resolvedPath + "': " + Mix_GetError());
			isPlaying = false;
			return false;
		}

		activeAudioStream = this;
		isPlaying = true;
		return true;
	}

	void AudioStreamComponent::Stop()
	{
		if (activeAudioStream == this)
		{
			Mix_HaltMusic();
			activeAudioStream = nullptr;
		}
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

		ReleaseMusic();
		music = Mix_LoadMUS(resolvedPath.c_str());
		if (!music)
		{
			LOG_ERROR("Could not load AudioStream '" + resolvedPath + "': " + Mix_GetError());
			return false;
		}

		resolvedAudioPath = resolvedPath;
		return true;
	}

	void AudioStreamComponent::ReleaseMusic()
	{
		if (activeAudioStream == this)
			Stop();
		if (music)
			Mix_FreeMusic(music);
		music = nullptr;
		resolvedAudioPath.clear();
	}
}
