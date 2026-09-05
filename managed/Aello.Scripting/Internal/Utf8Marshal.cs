using System;
using System.Text;

namespace Aello.Internal;

/// <summary>
/// Keeps every UTF-8 <c>fixed</c>-pointer marshal in one place instead of each
/// public call site pinning its own buffer.
/// </summary>
internal static unsafe class Utf8Marshal
{
    /// <summary>UTF-8 encodes and writes <paramref name="message"/> to the engine log.</summary>
    public static void Log(int level, string message)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(message);
        fixed (byte* p = utf8)
        {
            Bridge.Api.Log(level, p, utf8.Length);
        }
    }

    /// <summary>Looks up an entity by name; see <see cref="Bridge.Api"/>'s <c>FindEntityByName</c>.</summary>
    public static ulong FindEntityByName(IntPtr registry, string name)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(name);
        fixed (byte* p = utf8)
        {
            return Bridge.Api.FindEntityByName(registry.ToPointer(), p, utf8.Length);
        }
    }

    /// <summary>Looks up entities by tag; see <see cref="Bridge.Api"/>'s <c>FindEntitiesByTag</c>.</summary>
    public static int FindEntitiesByTag(IntPtr registry, string tag, ulong* handles, int capacity)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(tag);
        fixed (byte* p = utf8)
        {
            return Bridge.Api.FindEntitiesByTag(registry.ToPointer(), p, utf8.Length, handles, capacity);
        }
    }

    /// <summary>Plays a clip once; see <see cref="Bridge.Api"/>'s <c>AudioPlayOneShot</c>.</summary>
    public static void AudioPlayOneShot(string clip, float volume)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(clip);
        fixed (byte* p = utf8)
        {
            Bridge.Api.AudioPlayOneShot(p, utf8.Length, volume);
        }
    }

    /// <summary>Starts a looping clip; see <see cref="Bridge.Api"/>'s <c>AudioPlayLooping</c>.</summary>
    public static ulong AudioPlayLooping(string clip, float volume)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(clip);
        fixed (byte* p = utf8)
        {
            return Bridge.Api.AudioPlayLooping(p, utf8.Length, volume);
        }
    }
}
