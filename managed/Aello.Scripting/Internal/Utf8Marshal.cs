using System;
using System.Text;

namespace Aello.Internal;

internal static unsafe class Utf8Marshal
{
    public static void Log(int level, string message)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(message);
        fixed (byte* p = utf8)
        {
            Bridge.Api.Log(level, p, utf8.Length);
        }
    }

    public static ulong FindEntityByName(ulong registry, string name)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(name);
        fixed (byte* p = utf8)
        {
            return Bridge.Api.FindEntityByName(ScriptThread.Verified(registry), p, utf8.Length);
        }
    }

    public static int FindEntitiesByTag(ulong registry, string tag, ulong* handles, int capacity)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(tag);
        fixed (byte* p = utf8)
        {
            return Bridge.Api.FindEntitiesByTag(ScriptThread.Verified(registry), p, utf8.Length, handles, capacity);
        }
    }

    public static void AudioPlayOneShot(string clip, float volume)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(clip);
        fixed (byte* p = utf8)
        {
            Bridge.Api.AudioPlayOneShot(p, utf8.Length, volume);
        }
    }

    public static ulong AudioPlayLooping(string clip, float volume)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(clip);
        fixed (byte* p = utf8)
        {
            return Bridge.Api.AudioPlayLooping(p, utf8.Length, volume);
        }
    }
}
