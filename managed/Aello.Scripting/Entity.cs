using System;
using Aello.Internal;

namespace Aello;

/// <summary>
/// A handle to an entity in the running world. Carries the native registry
/// pointer so component accessors can reach back into the engine.
/// </summary>
public readonly struct Entity : IEquatable<Entity>
{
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

    /// <summary>Try to get the entity's RigidBody.</summary>
    public unsafe bool TryGetRigidBody(out RigidBodyRef rigidBody)
    {
        void* ptr = Bridge.Api.GetRigidBody(Registry.ToPointer(), Packed);
        rigidBody = new RigidBodyRef(ptr);
        return ptr != null;
    }

    public bool Equals(Entity other) => Packed == other.Packed;
    public override bool Equals(object? obj) => obj is Entity e && Equals(e);
    public override int GetHashCode() => Packed.GetHashCode();
    public static bool operator ==(Entity a, Entity b) => a.Packed == b.Packed;
    public static bool operator !=(Entity a, Entity b) => a.Packed != b.Packed;
}
