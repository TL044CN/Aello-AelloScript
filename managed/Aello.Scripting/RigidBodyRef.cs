using System;
using System.Numerics;
using System.Runtime.InteropServices;
using Aello.Internal;

namespace Aello;

/// <summary>Live access to a RigidBody component.</summary>
/// <remarks>You can store this reference. A property access throws InvalidOperationException if IsValid is false.</remarks>
public readonly struct RigidBodyRef : INativeComponentRef<RigidBodyRef>
{
    private readonly Entity mEntity;

    [StructLayout(LayoutKind.Sequential)]
    private struct Layout
    {
        public Vector3 Velocity;
    }

    internal RigidBodyRef(Entity entity) => mEntity = entity;

    /// <inheritdoc/>
    public static RigidBodyRef FromEntity(Entity entity) => new RigidBodyRef(entity);

    /// <summary>Whether the entity is alive and has a RigidBody.</summary>
    public unsafe bool IsValid => TryResolve() != null;

    private unsafe Layout* TryResolve() =>
        (Layout*)Bridge.Api.GetRigidBody(mEntity.Registry.ToPointer(), mEntity.Packed);

    private unsafe Layout* Resolve()
    {
        Layout* ptr = TryResolve();
        if (ptr == null) throw new InvalidOperationException("Entity has no RigidBody");
        return ptr;
    }

    /// <summary>The body's linear velocity.</summary>
    public unsafe Vector3 Velocity
    {
        get => Resolve()->Velocity;
        set => Resolve()->Velocity = value;
    }
}
