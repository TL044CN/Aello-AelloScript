using System;

namespace Aello.Internal;

/// <summary>Limits world access to the threads that run script hooks.</summary>
internal static class ScriptThread
{
    [ThreadStatic] private static bool sRunsHooks;

    /// <summary>Mark the current thread as a script hook thread.</summary>
    public static void Claim() => sRunsHooks = true;

    /// <summary>Get a world id for a native call.</summary>
    /// <exception cref="InvalidOperationException">The current thread does not run script hooks.</exception>
    public static ulong Verified(ulong world)
    {
        if (!sRunsHooks)
            throw new InvalidOperationException("Access the world only on the thread that runs script hooks");
        return world;
    }
}
