using System;
using System.Numerics;
using System.Runtime.InteropServices;
using Aello.Internal;

namespace Aello;

/// <summary>A handle to an entity in the running world.</summary>
/// <remarks>Members that access the world throw InvalidOperationException on a thread that does not run script hooks.</remarks>
public readonly struct Entity : IEquatable<Entity>
{
    internal const ulong InvalidPacked = 0xFFFFFFFFUL;

    internal readonly ulong Packed;
    internal readonly ulong Registry;

    internal Entity(ulong packed, ulong registry)
    {
        Packed = packed;
        Registry = registry;
    }

    internal ulong NativeRegistry => ScriptThread.Verified(Registry);

    /// <summary>The entity's index (lower 32 bits of the packed handle).</summary>
    public uint Index => (uint)(Packed & 0xFFFFFFFF);

    /// <summary>The entity's generation (upper 32 bits).</summary>
    public uint Generation => (uint)(Packed >> 32);

    /// <summary>Whether this handle still refers to a live entity in the registry.</summary>
    public unsafe bool IsValid => Bridge.Api.GetEntity(NativeRegistry, Packed) != null;

    /// <summary>The entity's persistent ID, or 0 if unassigned.</summary>
    /// <remarks>The World that instantiated this entity always assigns an ID. Scripts that create entities directly leave it 0.</remarks>
    public unsafe ulong Id => Bridge.Api.GetEntityId(NativeRegistry, Packed);

    /// <summary>The entity's Transform component.</summary>
    /// <exception cref="InvalidOperationException">The entity has no Transform.</exception>
    public TransformRef Transform
    {
        get
        {
            var transform = new TransformRef(this);
            if (!transform.IsValid) throw new InvalidOperationException("Entity has no Transform");
            return transform;
        }
    }

    /// <summary>Get a native component from this entity.</summary>
    /// <remarks>Always check the result's IsValid property before using it, since the entity may not have that component type.</remarks>
    /// <typeparam name="T">The component Ref type to look up.</typeparam>
    public T GetComponent<T>() where T : struct, INativeComponentRef<T>, allows ref struct => T.FromEntity(this);

    /// <summary>Get this entity's managed script of a given type.</summary>
    /// <typeparam name="T">The Script subclass to look for.</typeparam>
    /// <returns>The live script instance, or null if this entity has no script of type T.</returns>
    public unsafe T? GetScript<T>() where T : Script
    {
        void* handle = Bridge.Api.GetScriptHandle(NativeRegistry, Packed);
        if (handle == null) return null;
        return GCHandle.FromIntPtr((nint)handle).Target as T;
    }

    /// <summary>Queue this entity for destruction.</summary>
    /// <remarks>The entity stays alive for the current physics step. This handle becomes invalid after.</remarks>
    public unsafe void Destroy() => Bridge.Api.DestroyEntity(NativeRegistry, Packed);

    /// <summary>Set this entity's renderable tint color.</summary>
    /// <remarks>The authored color is multiplied by this tint. Use (1,1,1) to restore the original appearance.</remarks>
    /// <param name="color">Linear RGB multiplier.</param>
    public unsafe void SetTint(Vector3 color) =>
        Bridge.Api.RenderSetTint(NativeRegistry, Packed, color.X, color.Y, color.Z);

    /// <summary>Set this entity's renderable to an atlas frame.</summary>
    /// <remarks>The material's AlbedoMap must bind to an atlas Line. The index selects the frame within that Line. This is a no-op if no atlas is bound.</remarks>
    /// <param name="index">Zero-based frame index into the atlas Line.</param>
    public unsafe void SetFrame(int index) =>
        Bridge.Api.RenderSetMaterialFrame(NativeRegistry, Packed, index);

    /// <summary>True if this handle refers to the same entity as another.</summary>
    /// <param name="other">The handle to compare.</param>
    public bool Equals(Entity other) => Packed == other.Packed;

    /// <inheritdoc cref="Equals(Entity)"/>
    public override bool Equals(object? obj) => obj is Entity e && Equals(e);

#pragma warning disable CS1591
    public override int GetHashCode() => Packed.GetHashCode();

    /// <inheritdoc cref="Equals(Entity)"/>
    public static bool operator ==(Entity a, Entity b) => a.Packed == b.Packed;

    public static bool operator !=(Entity a, Entity b) => a.Packed != b.Packed;
#pragma warning restore CS1591
}
