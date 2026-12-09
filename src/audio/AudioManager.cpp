#include "audio/AudioManager.h"

#include "Log.h"
#include <algorithm>
#include <cstdint>

namespace Modwin
{
	bool AudioManager::Init()
	{
		m_DeviceId = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
		if (m_DeviceId == 0)
		{
			Log::GetCoreLogger()->error("Failed to open audio device: {}", SDL_GetError());
			return false;
		}

		m_MusicStream = SDL_CreateAudioStream(nullptr, nullptr);
		if (!m_MusicStream || !SDL_BindAudioStream(m_DeviceId, m_MusicStream))
		{
			Log::GetCoreLogger()->error("Failed to bind music stream to device {}: {}", m_DeviceId, SDL_GetError());
			return false;
		}

		for (std::size_t i = 0; i < MaxSfxChannels; ++i)
		{
			m_SfxChannels[i] = SDL_CreateAudioStream(nullptr, nullptr);
			if (!m_SfxChannels[i] || !SDL_BindAudioStream(m_DeviceId, m_SfxChannels[i]))
			{
				Log::GetCoreLogger()->error("Failed to bind SFX channel {} to device {}: {}", i, m_DeviceId, SDL_GetError());
				return false;
			}
		}

		if (!SDL_ResumeAudioDevice(m_DeviceId))
		{
			Log::GetCoreLogger()->error("Failed to resume playback on audio device {}: {}", m_DeviceId, SDL_GetError());
			return false;
		}

		const char* deviceName = SDL_GetAudioDeviceName(m_DeviceId);
		Log::GetCoreLogger()->info(
			"Audio driver: {}; device ID: {}; device name: {}; paused: {}; music stream device: {}",
			SDL_GetCurrentAudioDriver(),
			m_DeviceId,
			deviceName ? deviceName : "(unknown)",
			SDL_AudioDevicePaused(m_DeviceId),
			SDL_GetAudioStreamDevice(m_MusicStream));

		return true;
	}

	void AudioManager::Update()
	{
		if (m_LoopMusic && m_MusicTrack && m_MusicStream)
		{
			const int queuedBytes = SDL_GetAudioStreamQueued(m_MusicStream);
			const int refillThreshold = static_cast<int>(m_MusicTrack->GetLength() / 2);
			if (queuedBytes >= 0 && queuedBytes < refillThreshold)
			{
				if (!SDL_PutAudioStreamData(
						m_MusicStream,
						m_MusicTrack->GetBuffer(),
						static_cast<int>(m_MusicTrack->GetLength())))
				{
					Log::GetCoreLogger()->error("Failed to loop music stream: {}", SDL_GetError());
				}
			}
		}
	}

	void AudioManager::Shutdown()
	{
		if (m_MusicStream)
		{
			SDL_DestroyAudioStream(m_MusicStream);
			m_MusicStream = nullptr;
		}

		for (SDL_AudioStream*& stream : m_SfxChannels)
		{
			if (stream)
			{
				SDL_DestroyAudioStream(stream);
				stream = nullptr;
			}
		}

		m_SoundClips.clear();
		m_MusicTrack.reset();
		m_MusicPath.clear();

		if (m_DeviceId != 0)
		{
			SDL_CloseAudioDevice(m_DeviceId);
			m_DeviceId = 0;
		}
	}

	bool AudioManager::PlayMusic(const std::string& path, bool loop)
	{
		if (!m_MusicStream)
		{
			Log::GetCoreLogger()->error("Music audio stream is null.");
			return false;
		}

		m_LoopMusic = loop;
		const bool trackChanged = (m_MusicPath != path || m_MusicTrack == nullptr);
		if (trackChanged)
		{
			auto newTrack = std::make_unique<SoundClip>(path);
			if (!newTrack->IsValid())
			{
				Log::GetCoreLogger()->error("Music track is invalid: {}", path);
				return false;
			}
			m_MusicPath = path;
			m_MusicTrack = std::move(newTrack);

		}

		if (trackChanged || SDL_GetAudioStreamQueued(m_MusicStream) == 0)
		{
			if (!SDL_ClearAudioStream(m_MusicStream))
			{
				Log::GetCoreLogger()->error("SDL_ClearAudioStream failed: {}", SDL_GetError());
				return false;
			}
			if (!SDL_SetAudioStreamGain(m_MusicStream, m_MusicVolume))
			{
				Log::GetCoreLogger()->error("SDL_SetAudioStreamGain failed: {}", SDL_GetError());
				return false;
			}
			if (!SDL_SetAudioStreamFormat(m_MusicStream, &m_MusicTrack->GetSpec(), nullptr))
			{
				Log::GetCoreLogger()->error("SDL_SetAudioStreamFormat failed: {}", SDL_GetError());
				return false;
			}
			if (!SDL_PutAudioStreamData(
					m_MusicStream,
					m_MusicTrack->GetBuffer(),
					static_cast<int>(m_MusicTrack->GetLength())))
			{
				Log::GetCoreLogger()->error("SDL_PutAudioStreamData failed: {}", SDL_GetError());
				return false;
			}

			const auto& spec = m_MusicTrack->GetSpec();
			Log::GetCoreLogger()->info(
				"Playing music '{}' (format={}, channels={}, freq={} Hz, bytes={})",
				m_MusicPath,
				static_cast<int>(spec.format),
				spec.channels,
				spec.freq,
				SDL_GetAudioStreamQueued(m_MusicStream));
		}
		else
		{
			const auto& spec = m_MusicTrack->GetSpec();
			SDL_ResumeAudioDevice(m_DeviceId);
			Log::GetCoreLogger()->info(
				"Playing music '{}' (format={}, channels={}, freq={} Hz, bytes={})",
				m_MusicPath,
				static_cast<int>(spec.format),
				spec.channels,
				spec.freq,
				SDL_GetAudioStreamQueued(m_MusicStream));
		}

		return true;
	}

	void AudioManager::SetMusicVolume(float volume)
	{
		m_MusicVolume = std::clamp(volume, 0.0F, 1.0F);
		if (m_MusicStream)
		{
			SDL_SetAudioStreamGain(m_MusicStream, m_MusicVolume);
		}
	}

	void AudioManager::PlaySfx(const std::string& soundId, float volume)
	{
		const auto iter = m_SoundClips.find(soundId);
		if (iter == m_SoundClips.end())
		{
			Log::GetCoreLogger()->warn("Sound effect '{}' not found in audio bank.", soundId);
			return;
		}

		const SoundClip& clip = iter->second;
		SDL_AudioStream* allocStream = nullptr;

		for (SDL_AudioStream* stream : m_SfxChannels)
		{
			if (stream && SDL_GetAudioStreamQueued(stream) == 0)
			{
				allocStream = stream;
				break;
			}
		}

		if (allocStream == nullptr)
		{
			allocStream = m_SfxChannels[m_NextChannelIndex];
			m_NextChannelIndex = (m_NextChannelIndex + 1) % MaxSfxChannels;
		}

		if (!allocStream || !SDL_ClearAudioStream(allocStream))
		{
			Log::GetCoreLogger()->error("Failed to clear SFX stream for '{}': {}", soundId, SDL_GetError());
			return;
		}

		const float finalVolume = std::clamp(volume * m_SfxVolume, 0.0F, 1.0F);
		if (!SDL_SetAudioStreamGain(allocStream, finalVolume) ||
			!SDL_SetAudioStreamFormat(allocStream, &clip.GetSpec(), nullptr) ||
			!SDL_PutAudioStreamData(allocStream, clip.GetBuffer(), static_cast<int>(clip.GetLength())))
		{
			Log::GetCoreLogger()->error("Failed to play SFX '{}': {}", soundId, SDL_GetError());
		}
	}

	void AudioManager::SetSfxVolume(float volume)
	{
		m_SfxVolume = std::clamp(volume, 0.0F, 1.0F);
	}

	bool AudioManager::LoadSfx(const std::string& soundId, const std::filesystem::path& path)
	{
		SoundClip clip(path);
		if (!clip.IsValid())
		{
			Log::GetCoreLogger()->error("Unable to load sound effect '{}' at {}: {}", soundId, path.string(), SDL_GetError());
			return false;
		}
		if (!m_SoundClips.emplace(soundId, std::move(clip)).second)
		{
			Log::GetCoreLogger()->error("Sound effect '{}' already loaded.", soundId);
			return false;
		}
		return true;
	}

	bool AudioManager::LoadMusic(const std::string& path)
	{
		auto clip = std::make_unique<SoundClip>(path);
		if (!clip->IsValid())
		{
			Log::GetCoreLogger()->error("Music track not found at {}: {}", path, SDL_GetError());
			return false;
		}
		m_MusicPath = path;
		m_MusicTrack = std::move(clip);
		return true;
	}
}