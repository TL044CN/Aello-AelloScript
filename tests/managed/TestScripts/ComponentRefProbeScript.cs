using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>
/// Exercises Entity.GetComponent&lt;T&gt;(): RigidBodyRef (replacing the old
/// TryGetRigidBody) and OrbitCameraControllerRef (retargeting/redistancing an
/// already-authored camera at runtime, the actual motivating use case).
/// </summary>
/// <remarks>
/// Signals through its own Transform: Position.x = 1 if the RigidBodyRef
/// velocity round-tripped, Position.y = 1 if the OrbitCameraControllerRef's
/// initial Target matched the authored one, Position.z = 1 if Distance
/// round-tripped, Scale.x = 1 if retargeting to a different entity stuck.
/// </remarks>
public class ComponentRefProbeScript : Script
{
    protected override void OnCreate()
    {
        var transform = Entity.Transform;

        var rigidBody = Entity.GetComponent<RigidBodyRef>();
        rigidBody.Velocity = new Vector3(1f, 2f, 3f);
        bool rigidBodyRoundTrips = rigidBody.IsValid && rigidBody.Velocity == new Vector3(1f, 2f, 3f);

        var camera = Entity.GetComponent<OrbitCameraControllerRef>();
        Entity? originalTarget = Query.ByName("OriginalTarget");
        bool initialTargetMatched =
            camera.IsValid && camera.Target.HasValue && originalTarget.HasValue && camera.Target.Value.Equals(originalTarget.Value);

        camera.Distance = 9.5f;
        bool distanceRoundTrips = camera.Distance == 9.5f;

        Entity? newTarget = Query.ByName("NewTarget");
        camera.Target = newTarget;
        bool retargeted = newTarget.HasValue && camera.Target.HasValue && camera.Target.Value.Equals(newTarget.Value);

        transform.Position =
            new Vector3(rigidBodyRoundTrips ? 1f : 0f, initialTargetMatched ? 1f : 0f, distanceRoundTrips ? 1f : 0f);
        transform.Scale = new Vector3(retargeted ? 1f : 0f, 1f, 1f);
    }
}
