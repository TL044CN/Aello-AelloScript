using System;
using System.Collections.Generic;
using Aello.Internal;

namespace Aello;

/// <summary>Look up entities in the world by ID, name, or tag.</summary>
public readonly unsafe struct Query
{
    /// <summary>The most entities a single <see cref="ByTag"/> call will return; extra matches are dropped.</summary>
    private const int ceMaxTagMatches = 256;

    private readonly ulong mRegistry;

    internal Query(ulong registry) => mRegistry = registry;

    /// <summary>Find an entity by its persistent ID.</summary>
    /// <param name="id">The ID to search for.</param>
    /// <returns>The matching entity, or null if not found.</returns>
    public Entity? ById(ulong id)
    {
        ulong packed = Bridge.Api.FindEntityById(ScriptThread.Verified(mRegistry), id);
        return packed == Aello.Entity.InvalidPacked ? null : new Entity(packed, mRegistry);
    }

    /// <summary>Find an entity by its name.</summary>
    /// <remarks>The entity must have a Name component. Names are unique.</remarks>
    /// <param name="name">The name to search for.</param>
    /// <returns>The matching entity, or null if not found.</returns>
    public Entity? ByName(string name)
    {
        ulong packed = Utf8Marshal.FindEntityByName(mRegistry, name);
        return packed == Aello.Entity.InvalidPacked ? null : new Entity(packed, mRegistry);
    }

    /// <summary>Find all entities with a given tag.</summary>
    /// <remarks>The entity must have a Tags component. Multiple entities can have the same tag.</remarks>
    /// <param name="tag">The tag to search for.</param>
    /// <returns>All matching entities in no particular order. Empty if none match.</returns>
    public List<Entity> ByTag(string tag)
    {
        ulong* handles = stackalloc ulong[ceMaxTagMatches];
        int count = Utf8Marshal.FindEntitiesByTag(mRegistry, tag, handles, ceMaxTagMatches);

        int written = Math.Min(count, ceMaxTagMatches);
        var result = new List<Entity>(written);
        for (int i = 0; i < written; i++) result.Add(new Entity(handles[i], mRegistry));
        return result;
    }
}
