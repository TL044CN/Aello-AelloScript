using System.Numerics;
using System.Runtime.InteropServices;
using Aello.Internal;

namespace Aello;

/// <summary>Live access to an entity's Transform component.</summary>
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

    /// <summary>The entity's forward direction in world space.</summary>
    public unsafe Vector3 Forward => Vector3.Transform(-Vector3.UnitZ, Rotation);

    /// <summary>The entity's local +X axis in world space.</summary>
    public unsafe Vector3 Right => Vector3.Transform(Vector3.UnitX, Rotation);

    /// <summary>The entity's local +Y axis in world space.</summary>
    public unsafe Vector3 Up => Vector3.Transform(Vector3.UnitY, Rotation);
}
