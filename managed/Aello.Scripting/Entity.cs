using System;
using System.Runtime.InteropServices;
using Aello.Internal;

namespace Aello;

//! @ingroup csharp_entity_components
/// <summary>
/// A handle to an entity in the running world. Carries the native registry
/// pointer so component accessors can reach back into the engine.
/// </summary>
public readonly struct Entity : IEquatable<Entity>
{
    /// <summary>
    /// The packed value of an invalid/not-found entity handle - index
    /// <c>Aello::Entity::ceInvalidIndex</c> (native side), generation 0.
    /// </summary>
    internal const ulong InvalidPacked = 0xFFFFFFFFUL;

    internal readonly ulong Packed;
    internal readonly IntPtr Registry;

    internal Entity(ulong packed, IntPtr registry)
    {
        Packed = packed;
        Registry = registry;
    }

    /// <summary>The entity's index (lower 32 bits of the packed handle).</summary>
    public uint Index => (uint)(Packed & 0xFFFFFFFF);

    /// <summary>The entity's generation (upper 32 bits).</summary>
    public uint Generation => (uint)(Packed >> 32);

    /// <summary>Whether this handle still refers to a live entity in the registry.</summary>
    public unsafe bool IsValid => Bridge.Api.GetEntity(Registry.ToPointer(), Packed) != null;

    /// <summary>
    /// The entity's persistent id (stable across saves/reloads, always assigned
    /// by the World it was placed in), or 0 if it has none, e.g. an entity
    /// created directly by a script rather than instantiated from a World.
    /// </summary>
    public unsafe ulong Id => Bridge.Api.GetEntityId(Registry.ToPointer(), Packed);

    /// <summary>
    /// The entity's Transform. Only valid to touch synchronously inside a hook -
    /// it wraps a native pointer that a registry mutation can invalidate.
    /// </summary>
    /// <exception cref="InvalidOperationException">The entity has no Transform.</exception>
    public unsafe TransformRef Transform
    {
        get
        {
            void* ptr = Bridge.Api.GetTransform(Registry.ToPointer(), Packed);
            if (ptr == null) throw new InvalidOperationException("Entity has no Transform");
            return new TransformRef(ptr);
        }
    }

    /// <summary>
    /// Gets a live view of one of this entity's native components (e.g.
    /// <see cref="RigidBodyRef"/>, <see cref="OrbitCameraControllerRef"/>).
    /// Always check the result's own <c>IsValid</c> before reading/writing
    /// through it, since the entity may not actually have that component.
    /// </summary>
    /// <typeparam name="T">The component Ref type to look up.</typeparam>
    public T GetComponent<T>() where T : struct, INativeComponentRef<T>, allows ref struct => T.FromEntity(this);

    /// <summary>
    /// Gets this entity's currently-live managed script instance, if it has one of
    /// type <typeparamref name="T"/>, the same idea as GetComponent in other
    /// engines. Lets one script directly read/write another entity's script's
    /// public fields and call its public methods, instead of a separate
    /// message-passing mechanism.
    /// </summary>
    /// <typeparam name="T">The Script subclass to look for.</typeparam>
    /// <returns>
    /// The live instance, or null if this entity has no script, or its script
    /// isn't a <typeparamref name="T"/>.
    /// </returns>
    public unsafe T? GetScript<T>() where T : Script
    {
        void* handle = Bridge.Api.GetScriptHandle(Registry.ToPointer(), Packed);
        if (handle == null) return null;
        return GCHandle.FromIntPtr((nint)handle).Target as T;
    }

    /// <summary>Whether two handles refer to the same entity (same index and generation).</summary>
    /// <param name="other">The handle to compare against.</param>
    public bool Equals(Entity other) => Packed == other.Packed;

    /// <inheritdoc cref="Equals(Entity)"/>
    public override bool Equals(object? obj) => obj is Entity e && Equals(e);

    /// <summary>A hash code consistent with <see cref="Equals(Entity)"/>.</summary>
    public override int GetHashCode() => Packed.GetHashCode();

    /// <inheritdoc cref="Equals(Entity)"/>
    public static bool operator ==(Entity a, Entity b) => a.Packed == b.Packed;

    /// <summary>The negation of <see cref="operator =="/>.</summary>
    public static bool operator !=(Entity a, Entity b) => a.Packed != b.Packed;
}
