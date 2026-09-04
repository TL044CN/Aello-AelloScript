using Aello.Internal;

namespace Aello;

/// <summary>
/// A live view over an entity's <c>ThirdPersonCameraControllerComponent</c>.
/// See <see cref="OrbitCameraControllerRef"/> for why this isn't a raw-pointer-overlay Ref.
/// </summary>
public readonly struct ThirdPersonCameraControllerRef : INativeComponentRef<ThirdPersonCameraControllerRef>
{
    private const string ceTag = "ThirdPersonCameraController";

    private readonly Entity mEntity;

    private ThirdPersonCameraControllerRef(Entity entity) => mEntity = entity;

    /// <inheritdoc/>
    public static ThirdPersonCameraControllerRef FromEntity(Entity entity) => new ThirdPersonCameraControllerRef(entity);

    /// <summary>Whether the entity currently has a ThirdPersonCameraControllerComponent.</summary>
    public bool IsValid => ComponentFieldAccess.HasComponent(mEntity, ceTag);

    /// <summary>
    /// The entity this camera follows. Live: CameraControllerSystem re-reads
    /// this every frame, so changing it retargets an already-running camera.
    /// An unset/null target falls back to following the world origin.
    /// </summary>
    public Entity? Target
    {
        get
        {
            string idText = ComponentFieldAccess.GetString(mEntity, ceTag, "target");
            if (idText.Length == 0 || !ulong.TryParse(idText, out ulong id) || id == 0) return null;
            return new Query(mEntity.Registry).ById(id);
        }
        set => ComponentFieldAccess.SetString(mEntity, ceTag, "target", value?.Id.ToString() ?? "");
    }

    /// <summary>
    /// The follow distance. Live: CameraControllerSystem re-reads this every
    /// frame (after the camera's first frame), so changing it zooms an
    /// already-running camera.
    /// </summary>
    public float Distance
    {
        get => ComponentFieldAccess.GetFloat(mEntity, ceTag, "distance");
        set => ComponentFieldAccess.SetFloat(mEntity, ceTag, "distance", value);
    }

    /// <summary>
    /// The camera's starting yaw, in radians. Initial-only: ThirdPersonCameraController
    /// has no live yaw setter, so changing this after the camera has already
    /// started has no visible effect; read only, for that reason.
    /// </summary>
    public float Yaw => ComponentFieldAccess.GetFloat(mEntity, ceTag, "yaw");

    /// <summary>The camera's starting pitch, in radians. Initial-only, see <see cref="Yaw"/>.</summary>
    public float Pitch => ComponentFieldAccess.GetFloat(mEntity, ceTag, "pitch");
}
