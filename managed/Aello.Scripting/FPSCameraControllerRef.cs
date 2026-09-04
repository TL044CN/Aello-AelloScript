using Aello.Internal;

namespace Aello;

/// <summary>
/// A live view over an entity's <c>FPSCameraControllerComponent</c>. Both
/// fields are read every frame by CameraControllerSystem, so changing either
/// one takes effect on an already-running camera.
/// </summary>
public readonly struct FPSCameraControllerRef : INativeComponentRef<FPSCameraControllerRef>
{
    private const string ceTag = "FPSCameraController";

    private readonly Entity mEntity;

    private FPSCameraControllerRef(Entity entity) => mEntity = entity;

    /// <inheritdoc/>
    public static FPSCameraControllerRef FromEntity(Entity entity) => new FPSCameraControllerRef(entity);

    /// <summary>Whether the entity currently has an FPSCameraControllerComponent.</summary>
    public bool IsValid => ComponentFieldAccess.HasComponent(mEntity, ceTag);

    /// <summary>Movement speed, in world units per second.</summary>
    public float MoveSpeed
    {
        get => ComponentFieldAccess.GetFloat(mEntity, ceTag, "moveSpeed");
        set => ComponentFieldAccess.SetFloat(mEntity, ceTag, "moveSpeed", value);
    }

    /// <summary>Mouse-look sensitivity.</summary>
    public float LookSensitivity
    {
        get => ComponentFieldAccess.GetFloat(mEntity, ceTag, "lookSensitivity");
        set => ComponentFieldAccess.SetFloat(mEntity, ceTag, "lookSensitivity", value);
    }
}
