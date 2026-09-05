using System.Numerics;
using Aello;
using Aello.Internal;

namespace TestScripts;

/// <summary>
/// Verifies ComponentFieldAccess.GetVector3/SetVector3 round-trip a real
/// glm::vec3-kind reflected field (PointLightComponent.color) through the
/// actual native Vector3 field entry points, and that PerspectiveCameraRef no
/// longer throws for FieldOfView/Position/Rotation; a reported live crash
/// spam traced to it looking for nonexistent "position"/"rotation" fields on
/// the camera component itself (they live on the entity's own Transform instead).
/// </summary>
public class ComponentFieldVector3ProbeScript : Script
{
    protected override void OnCreate()
    {
        var transform = Entity.Transform;

        var originalColor = ComponentFieldAccess.GetVector3(Entity, "PointLight", "color");
        var newColor = new Vector3(0.25f, 0.5f, 0.75f);
        ComponentFieldAccess.SetVector3(Entity, "PointLight", "color", newColor);
        var roundTrippedColor = ComponentFieldAccess.GetVector3(Entity, "PointLight", "color");
        bool colorRoundTrips = roundTrippedColor == newColor && originalColor != newColor;

        var camera = Entity.GetComponent<PerspectiveCameraRef>();
        bool cameraNoLongerThrows = false;
        if (camera.IsValid)
        {
            camera.FieldOfView = 75.0f;
            float fov = camera.FieldOfView;
            var position = camera.Position;
            camera.Rotation = camera.Rotation;
            cameraNoLongerThrows = fov == 75.0f && position == transform.Position;
        }

        transform.Position = new Vector3(colorRoundTrips ? 1f : 0f, cameraNoLongerThrows ? 1f : 0f, 0f);
    }
}
