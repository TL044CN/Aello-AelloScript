using Aello.Internal;

namespace Aello;

/// <summary>
/// A live view over an entity's <c>OrbitCameraControllerComponent</c>. Unlike
/// <see cref="TransformRef"/>/<see cref="RigidBodyRef"/>, this doesn't overlay a
/// raw pointer (the native component also has a <c>std::string</c> field), so
/// it's a plain struct that re-reads through the entity on every access, safe
/// to store and reuse across frames, unlike a <c>ref struct</c> Ref.
/// </summary>
public readonly struct OrbitCameraControllerRef : INativeComponentRef<OrbitCameraControllerRef>
{
    private const string ceTag = "OrbitCameraController";

    private readonly Entity mEntity;

    private OrbitCameraControllerRef(Entity entity) => mEntity = entity;

    /// <inheritdoc/>
    public static OrbitCameraControllerRef FromEntity(Entity entity) => new OrbitCameraControllerRef(entity);

    /// <summary>Whether the entity currently has an OrbitCameraControllerComponent.</summary>
    public bool IsValid => ComponentFieldAccess.HasComponent(mEntity, ceTag);

    /// <summary>
    /// The entity this camera orbits, or null to orbit the world origin. Live:
    /// CameraControllerSystem re-reads this every frame, so changing it retargets
    /// an already-running camera.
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
    /// The orbit distance. Live: CameraControllerSystem re-reads this every
    /// frame (after the camera's first frame), so changing it zooms an
    /// already-running camera.
    /// </summary>
    public float Distance
    {
        get => ComponentFieldAccess.GetFloat(mEntity, ceTag, "distance");
        set => ComponentFieldAccess.SetFloat(mEntity, ceTag, "distance", value);
    }

    /// <summary>
    /// The camera's starting yaw, in radians. Initial-only: OrbitCameraController
    /// has no live yaw setter, so changing this after the camera has already
    /// started has no visible effect; read only, for that reason.
    /// </summary>
    public float Yaw => ComponentFieldAccess.GetFloat(mEntity, ceTag, "yaw");

    /// <summary>The camera's starting pitch, in radians. Initial-only, see <see cref="Yaw"/>.</summary>
    public float Pitch => ComponentFieldAccess.GetFloat(mEntity, ceTag, "pitch");
}
