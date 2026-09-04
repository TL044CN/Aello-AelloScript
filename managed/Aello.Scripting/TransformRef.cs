using System.Numerics;
using System.Runtime.InteropServices;
using Aello.Internal;

namespace Aello;

/// <summary>
/// A live view over a native <c>Aello::Transform</c> (position vec3, orientation
/// quat, scale vec3; 40 bytes, glm layout). A <c>ref struct</c> so it can't
/// outlive the hook call that produced it.
/// </summary>
public readonly ref struct TransformRef : INativeComponentRef<TransformRef>
{
    private readonly unsafe Layout* _ptr;

    [StructLayout(LayoutKind.Sequential)]
    private struct Layout
    {
        public Vector3 Position;
        public Quaternion Rotation;
        public Vector3 Scale;
    }

    internal unsafe TransformRef(void* ptr) => _ptr = (Layout*)ptr;

    /// <inheritdoc/>
    public static unsafe TransformRef FromEntity(Entity entity) =>
        new TransformRef(Bridge.Api.GetTransform(entity.Registry.ToPointer(), entity.Packed));

    /// <summary>Whether this reference points at a real Transform.</summary>
    public unsafe bool IsValid => _ptr != null;

    /// <summary>The entity's world-space position.</summary>
    public unsafe Vector3 Position
    {
        get => _ptr->Position;
        set => _ptr->Position = value;
    }

    /// <summary>The entity's orientation.</summary>
    public unsafe Quaternion Rotation
    {
        get => _ptr->Rotation;
        set => _ptr->Rotation = value;
    }

    /// <summary>The entity's per-axis scale.</summary>
    public unsafe Vector3 Scale
    {
        get => _ptr->Scale;
        set => _ptr->Scale = value;
    }
}
