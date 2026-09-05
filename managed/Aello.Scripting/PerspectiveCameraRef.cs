using Aello.Internal;
using System.Numerics;

namespace Aello;

/// <summary>
/// A live view over an entity's <c>PerspectiveCameraComponent</c>. FieldOfView
/// is read every frame by the engine's camera-building code, so changing it
/// takes effect on an already-running camera.
/// </summary>
public readonly struct PerspectiveCameraRef : INativeComponentRef<PerspectiveCameraRef>
{
    private const string ceTag = "PerspectiveCamera";

    private readonly Entity mEntity;

    private PerspectiveCameraRef(Entity entity) => mEntity = entity;

    /// <inheritdoc/>
    public static PerspectiveCameraRef FromEntity(Entity entity) => new PerspectiveCameraRef(entity);

    /// <summary>Whether the entity currently has a PerspectiveCameraComponent.</summary>
    public bool IsValid => ComponentFieldAccess.HasComponent(mEntity, ceTag);

    /// <summary>Vertical field of view, in degrees.</summary>
    public float FieldOfView
    {
        get => ComponentFieldAccess.GetFloat(mEntity, ceTag, "fovYDegrees");
        set => ComponentFieldAccess.SetFloat(mEntity, ceTag, "fovYDegrees", value);
    }

    /// <summary>
    /// The camera's position. PerspectiveCameraComponent doesn't store this
    /// itself; it comes from the entity's own Transform, so this just reads/
    /// writes <c>Entity.Transform.Position</c> on the same entity, as a
    /// convenience for code that's already holding a PerspectiveCameraRef.
    /// </summary>
    public Vector3 Position
    {
        get => mEntity.Transform.Position;
        set
        {
            var transform = mEntity.Transform;
            transform.Position = value;
        }
    }

    /// <summary>The camera's orientation; see <see cref="Position"/> for why this proxies Entity.Transform.</summary>
    public Quaternion Rotation
    {
        get => mEntity.Transform.Rotation;
        set
        {
            var transform = mEntity.Transform;
            transform.Rotation = value;
        }
    }
}