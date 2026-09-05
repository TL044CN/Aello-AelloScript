using Aello.Internal;

namespace Aello;

//! @ingroup csharp_api
/// <summary>
/// Plays sounds through the engine's audio system. Clips are named by their
/// AssetId or path (e.g. <c>"sound.footstep"</c>) and resolved against the open
/// project. Every call is a safe no-op when no audio device is available.
/// </summary>
public sealed class Audio
{
    private Audio() { }

    /// <summary>Play a clip once, fire-and-forget.</summary>
    /// <param name="clip">The clip's AssetId or path.</param>
    /// <param name="volume">Linear volume multiplier (1.0 = the clip's natural volume).</param>
    public static void PlayOneShot(string clip, float volume = 1.0f) => Utf8Marshal.AudioPlayOneShot(clip, volume);

    /// <summary>Start looping a clip.</summary>
    /// <param name="clip">The clip's AssetId or path.</param>
    /// <param name="volume">Linear volume multiplier (1.0 = the clip's natural volume).</param>
    /// <returns>A handle to control or stop this voice; invalid if playback could not start.</returns>
    public static AudioVoice PlayLooping(string clip, float volume = 1.0f) =>
        new AudioVoice(Utf8Marshal.AudioPlayLooping(clip, volume));

    /// <summary>Sample the current audio spectrum, for music-reactive effects.</summary>
    /// <param name="bins">Number of frequency bins to return (2-128).</param>
    /// <returns>Spectrum magnitudes, or all-zero when unavailable.</returns>
    public static unsafe float[] Spectrum(int bins = 64)
    {
        var result = new float[bins];
        fixed (float* p = result)
        {
            Bridge.Api.AudioSpectrum(p, bins);
        }
        return result;
    }
}

//! @ingroup csharp_api
/// <summary>A handle to one looping voice started by <see cref="Audio.PlayLooping"/>.</summary>
public readonly struct AudioVoice
{
    private readonly ulong mHandle;

    internal AudioVoice(ulong handle) => mHandle = handle;

    /// <summary>Whether this handle refers to a voice that actually started.</summary>
    public bool IsValid => mHandle != 0;

    /// <summary>Stop and discard this voice.</summary>
    public unsafe void Stop() => Bridge.Api.AudioStopVoice(mHandle);

    /// <summary>Pause this voice in place, keeping its playback position.</summary>
    public unsafe void Pause() => Bridge.Api.AudioPauseVoice(mHandle);

    /// <summary>Resume this voice from where <see cref="Pause"/> left it.</summary>
    public unsafe void Resume() => Bridge.Api.AudioResumeVoice(mHandle);

    /// <summary>Change this voice's volume live.</summary>
    /// <param name="volume">Linear volume multiplier (1.0 = the clip's natural volume).</param>
    public unsafe void SetVolume(float volume) => Bridge.Api.AudioSetVoiceVolume(mHandle, volume);
}
