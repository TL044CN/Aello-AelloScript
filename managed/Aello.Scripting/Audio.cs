using Aello.Internal;

namespace Aello;

/// <summary>Plays audio clips by AssetId or path.</summary>
/// <remarks>All calls safely do nothing when no audio device is available.</remarks>
public sealed class Audio
{
    private Audio() { }

    /// <summary>Play a clip once.</summary>
    /// <param name="clip">The clip's AssetId or path.</param>
    /// <param name="volume">Linear volume multiplier, where 1.0 is the clip's natural volume.</param>
    public static void PlayOneShot(string clip, float volume = 1.0f) => Utf8Marshal.AudioPlayOneShot(clip, volume);

    /// <summary>Start looping a clip.</summary>
    /// <param name="clip">The clip's AssetId or path.</param>
    /// <param name="volume">Linear volume multiplier, where 1.0 is the clip's natural volume.</param>
    /// <returns>A handle to control this voice. Invalid if playback did not start.</returns>
    public static AudioVoice PlayLooping(string clip, float volume = 1.0f) =>
        new AudioVoice(Utf8Marshal.AudioPlayLooping(clip, volume));

    /// <summary>Get the current audio spectrum for effects.</summary>
    /// <param name="bins">Number of frequency bins to return (2-128).</param>
    /// <returns>Spectrum magnitudes. Returns all-zero when unavailable.</returns>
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

/// <summary>A handle to control a looping voice.</summary>
/// <remarks>Obtain a handle through <see cref="Audio.PlayLooping"/>.</remarks>
public readonly struct AudioVoice
{
    private readonly ulong mHandle;

    internal AudioVoice(ulong handle) => mHandle = handle;

    /// <summary>True if this handle refers to a voice that started.</summary>
    public bool IsValid => mHandle != 0;

    /// <summary>Stop and discard this voice.</summary>
    public unsafe void Stop() => Bridge.Api.AudioStopVoice(mHandle);

    /// <summary>Pause this voice in place, keeping its playback position.</summary>
    public unsafe void Pause() => Bridge.Api.AudioPauseVoice(mHandle);

    /// <summary>Resume playback from where <see cref="Pause"/> stopped it.</summary>
    public unsafe void Resume() => Bridge.Api.AudioResumeVoice(mHandle);

    /// <summary>Set this voice's volume.</summary>
    /// <param name="volume">Linear volume multiplier, where 1.0 is the clip's natural volume.</param>
    public unsafe void SetVolume(float volume) => Bridge.Api.AudioSetVoiceVolume(mHandle, volume);
}
