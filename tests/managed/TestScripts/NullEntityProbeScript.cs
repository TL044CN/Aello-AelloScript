using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>
/// Exercises every Entity accessor on a never-assigned [Serialized] Entity
/// field (Registry = IntPtr.Zero, the exact shape a script author gets by
/// simply not picking anything in the Inspector). This used to crash the
/// whole engine: the native side dereferenced the null registry pointer
/// unconditionally, so even checking IsValid first didn't help.
/// </summary>
public class NullEntityProbeScript : Script
{
    [Serialized] public Entity mUnassigned;

    protected override void OnCreate()
    {
        var transform = Entity.Transform;

        bool isValidReportsFalse = !mUnassigned.IsValid;
        bool idIsZero = mUnassigned.Id == 0;
        var rigidBody = mUnassigned.GetComponent<RigidBodyRef>();
        bool rigidBodyInvalid = !rigidBody.IsValid;
        var camera = mUnassigned.GetComponent<OrbitCameraControllerRef>();
        bool cameraInvalid = !camera.IsValid;

        transform.Position =
            new Vector3(isValidReportsFalse ? 1f : 0f, idIsZero ? 1f : 0f, rigidBodyInvalid ? 1f : 0f);
        transform.Scale = new Vector3(cameraInvalid ? 1f : 0f, 1f, 1f);
    }
}
