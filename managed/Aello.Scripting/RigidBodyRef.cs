using System.Numerics;
using System.Runtime.InteropServices;
using Aello.Internal;

namespace Aello;

//! @ingroup csharp_entity_components
/// <summary>
/// A live view over a native <c>Aello::Physics::RigidBody</c>. v2 exposes only
/// the linear velocity. A <c>ref struct</c>: do not store it past a hook call.
/// </summary>
public readonly ref struct RigidBodyRef : INativeComponentRef<RigidBodyRef>
{
    private readonly unsafe Layout* _ptr;

    [StructLayout(LayoutKind.Sequential)]
    private struct Layout
    {
        public Vector3 Velocity;
        // inverseMass, restitution, drag, useGravity follow but aren't exposed yet
    }

    internal unsafe RigidBodyRef(void* ptr) => _ptr = (Layout*)ptr;

    /// <inheritdoc/>
    public static unsafe RigidBodyRef FromEntity(Entity entity) =>
        new RigidBodyRef(Bridge.Api.GetRigidBody(entity.Registry.ToPointer(), entity.Packed));

    /// <summary>Whether this reference points at a real RigidBody.</summary>
    public unsafe bool IsValid => _ptr != null;

    /// <summary>The body's linear velocity.</summary>
    public unsafe Vector3 Velocity
    {
        get => _ptr->Velocity;
        set => _ptr->Velocity = value;
    }
}
