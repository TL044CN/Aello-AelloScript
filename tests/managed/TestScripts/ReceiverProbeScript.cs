using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>The receiving half of the Entity.GetScript() cross-script smoke test; see SenderProbeScript.</summary>
public class ReceiverProbeScript : Script
{
    /// <summary>Set directly by SenderProbeScript through a live Entity.GetScript() reference.</summary>
    public float ReceivedValue;

    protected override void OnUpdate(float deltaTime)
    {
        if (ReceivedValue <= 0f) return;
        var transform = Entity.Transform;
        transform.Scale = new Vector3(2f, 1f, 1f);
    }
}
