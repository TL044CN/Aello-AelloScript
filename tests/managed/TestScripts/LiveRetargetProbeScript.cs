using Aello;

namespace TestScripts;

/// <summary>
/// Mirrors a reported user script exactly: every frame, retargets its own
/// ThirdPersonCameraControllerRef to a [Parameter] Entity field, on the same
/// entity CameraControllerSystem is already driving.
/// </summary>
public class LiveRetargetProbeScript : Script
{
    [Parameter] public Entity mFollowEntity;

    protected override void OnUpdate(float deltaTime)
    {
        var camController = Entity.GetComponent<ThirdPersonCameraControllerRef>();
        camController.Target = mFollowEntity;
    }
}
