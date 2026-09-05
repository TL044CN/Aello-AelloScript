using System;
using System.Collections.Generic;
using System.Text;
using Aello.Internal;

namespace Aello;

//! @ingroup csharp_api
/// <summary>
/// Looks up other entities in the same world as the script that reads it. Get
/// an instance from <see cref="Script.Query"/>.
/// </summary>
public readonly unsafe struct Query
{
    /// <summary>The most entities a single <see cref="ByTag"/> call will return; extra matches are dropped.</summary>
    private const int ceMaxTagMatches = 256;

    private readonly IntPtr mRegistry;

    internal Query(IntPtr registry) => mRegistry = registry;

    /// <summary>
    /// Looks up another entity in the same world by its persistent id (see
    /// <see cref="Entity.Id"/>), always works since every entity instantiated
    /// from a World has one.
    /// </summary>
    /// <param name="id">The id to look for.</param>
    /// <returns>The matching entity, or null if no entity currently has that id.</returns>
    public Entity? ById(ulong id)
    {
        ulong packed = Bridge.Api.FindEntityById(mRegistry.ToPointer(), id);
        return packed == Aello.Entity.InvalidPacked ? null : new Entity(packed, mRegistry);
    }

    /// <summary>
    /// Looks up another entity in the same world by its authored, enforced-unique
    /// name (requires a Name component; not every entity has one).
    /// </summary>
    /// <param name="name">The name to look for, as authored in the World/Entity editor.</param>
    /// <returns>The matching entity, or null if no entity currently has that name.</returns>
    public Entity? ByName(string name)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(name);
        ulong packed;
        fixed (byte* p = utf8)
        {
            packed = Bridge.Api.FindEntityByName(mRegistry.ToPointer(), p, utf8.Length);
        }
        return packed == Aello.Entity.InvalidPacked ? null : new Entity(packed, mRegistry);
    }

    /// <summary>
    /// Looks up every entity tagged with `tag` (requires a Tags component
    /// including it; not every entity has one, and unlike names, tags aren't
    /// unique, so more than one entity can match).
    /// </summary>
    /// <param name="tag">The tag to look for.</param>
    /// <returns>Every matching entity, in no particular order; empty if none currently have that tag.</returns>
    public List<Entity> ByTag(string tag)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(tag);
        ulong* handles = stackalloc ulong[ceMaxTagMatches];
        int count;
        fixed (byte* p = utf8)
        {
            count = Bridge.Api.FindEntitiesByTag(mRegistry.ToPointer(), p, utf8.Length, handles, ceMaxTagMatches);
        }

        int written = Math.Min(count, ceMaxTagMatches);
        var result = new List<Entity>(written);
        for (int i = 0; i < written; i++) result.Add(new Entity(handles[i], mRegistry));
        return result;
    }
}
