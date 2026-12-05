using System;
using System.Numerics;
using System.Runtime.InteropServices;
using Aello.Internal;

namespace Aello;

/// <summary>Live access to an entity's Transform component.</summary>
/// <remarks>You can store this reference. A property access throws InvalidOperationException if IsValid is false.</remarks>
public readonly struct TransformRef : INativeComponentRef<TransformRef>
{
    private readonly Entity mEntity;

    [StructLayout(LayoutKind.Sequential)]
    private struct Layout
    {
        public Vector3 Position;
        public Quaternion Rotation;
        public Vector3 Scale;
    }

    internal TransformRef(Entity entity) => mEntity = entity;

    /// <inheritdoc/>
    public static TransformRef FromEntity(Entity entity) => new TransformRef(entity);

    /// <summary>Whether the entity is alive and has a Transform.</summary>
    public unsafe bool IsValid => TryResolve() != null;

    private unsafe Layout* TryResolve() =>
        (Layout*)Bridge.Api.GetTransform(mEntity.Registry.ToPointer(), mEntity.Packed);

    private unsafe Layout* Resolve()
    {
        Layout* ptr = TryResolve();
        if (ptr == null) throw new InvalidOperationException("Entity has no Transform");
        return ptr;
    }

    /// <summary>The entity's world-space position.</summary>
    public unsafe Vector3 Position
    {
        get => Resolve()->Position;
        set => Resolve()->Position = value;
    }

    /// <summary>The entity's orientation.</summary>
    public unsafe Quaternion Rotation
    {
        get => Resolve()->Rotation;
        set => Resolve()->Rotation = value;
    }

    /// <summary>The entity's per-axis scale.</summary>
    public unsafe Vector3 Scale
    {
        get => Resolve()->Scale;
        set => Resolve()->Scale = value;
    }

    /// <summary>The entity's forward direction in world space.</summary>
    public unsafe Vector3 Forward => Vector3.Transform(-Vector3.UnitZ, Rotation);

    /// <summary>The entity's local +X axis in world space.</summary>
    public unsafe Vector3 Right => Vector3.Transform(Vector3.UnitX, Rotation);

    /// <summary>The entity's local +Y axis in world space.</summary>
    public unsafe Vector3 Up => Vector3.Transform(Vector3.UnitY, Rotation);
}
