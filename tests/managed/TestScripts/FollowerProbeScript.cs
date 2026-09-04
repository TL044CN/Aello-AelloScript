using Aello;

namespace TestScripts;

/// <summary>
/// Mirrors the user's own testScript.cs exactly: reads another entity's
/// Transform.Position every frame through a [Serialized] Entity field and
/// copies it onto its own Transform; repro for a reported "position becomes
/// garbage after the first frame" bug when the target is a camera driven by
/// CameraControllerSystem.
/// </summary>
public class FollowerProbeScript : Script
{
    [Serialized] Entity mFollowEntity;

    protected override void OnUpdate(float deltaTime)
    {
        var t = Entity.Transform;
        var t2 = mFollowEntity.Transform;
        t.Position = t2.Position;
    }
}
