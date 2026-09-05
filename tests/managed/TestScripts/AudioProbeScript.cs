using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>Exercises the Aello.Audio API surface: one-shot, looping voice control, and Spectrum().</summary>
/// <remarks>
/// The test harness never binds an audio device, so every call is a safe no-op:
/// PlayLooping returns an invalid voice, Spectrum returns a zero-filled array of
/// the requested length. Signals results through its own Transform (Position.x = 1
/// if every call completed without throwing, Position.y = 1 if the invalid voice
/// reports IsValid == false, Position.z = 1 if Spectrum(16) returned 16 values).
/// </remarks>
public class AudioProbeScript : Script
{
    protected override void OnCreate()
    {
        var transform = Entity.Transform;

        Audio.PlayOneShot("sound.does-not-exist");
        Audio.PlayOneShot("sound.does-not-exist", 0.25f);

        AudioVoice voice = Audio.PlayLooping("sound.does-not-exist");
        voice.SetVolume(0.5f);
        voice.Pause();
        voice.Resume();
        voice.Stop();

        float[] spectrum = Audio.Spectrum(16);

        transform.Position = new Vector3(1f, voice.IsValid ? 0f : 1f, spectrum.Length == 16 ? 1f : 0f);
    }
}
