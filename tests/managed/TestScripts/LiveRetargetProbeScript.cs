using Aello;

namespace TestScripts;

/// <summary>
/// Mirrors a reported user script exactly: every frame, retargets its own
/// ThirdPersonCameraControllerRef to a [Serialized] Entity field, on the same
/// entity CameraControllerSystem is already driving.
/// </summary>
public class LiveRetargetProbeScript : Script
{
    [Serialized] public Entity mFollowEntity;

    protected override void OnUpdate(float deltaTime)
    {
        var camController = Entity.GetComponent<ThirdPersonCameraControllerRef>();
        camController.Target = mFollowEntity;
    }
}
