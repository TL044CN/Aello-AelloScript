using System;
using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>
/// Verifies TransformRef.Forward/Right/Up are mutually orthonormal and match
/// the engine's own camera-forward convention (ICamera::getForward(), local
/// -Z), the basis camera-relative movement (script author reads a camera
/// entity's Forward/Right, flattens them, and drives another entity's
/// rotation/position) depends on.
/// </summary>
public class TransformDirectionsProbeScript : Script
{
    [Serialized] public Entity mCamera;

    protected override void OnCreate()
    {
        var transform = Entity.Transform;
        if (!mCamera.IsValid)
        {
            transform.Position = new Vector3(-1f, -1f, -1f);
            return;
        }

        var cameraTransform = mCamera.Transform;
        Vector3 forward = cameraTransform.Forward;
        Vector3 right = cameraTransform.Right;
        Vector3 up = cameraTransform.Up;

        bool orthonormal = MathF.Abs(Vector3.Dot(forward, right)) < 0.001f &&
                           MathF.Abs(Vector3.Dot(forward, up)) < 0.001f &&
                           MathF.Abs(Vector3.Dot(right, up)) < 0.001f && MathF.Abs(forward.Length() - 1f) < 0.001f;

        // The camera orbits the world origin by default, so "toward the
        // target" from the camera's own position is the expected look direction.
        Vector3 towardTarget = Vector3.Normalize(-cameraTransform.Position);
        bool forwardMatchesLookDirection = Vector3.Dot(forward, towardTarget) > 0.999f;

        transform.Position = new Vector3(orthonormal ? 1f : 0f, forwardMatchesLookDirection ? 1f : 0f, 0f);
    }
}
