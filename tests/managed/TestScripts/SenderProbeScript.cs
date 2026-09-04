using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>
/// Exercises Entity.GetScript(), the cross-script direct-reference smoke test.
/// Finds the "Receiver" entity by name, gets its live ReceiverProbeScript instance,
/// and sets a public field on it directly, the same pattern a camera script would
/// use to drive another entity's movement script. Signals success through its own
/// Transform (see ReceiverProbeScript for how the other side signals back).
/// </summary>
public class SenderProbeScript : Script
{
    private bool mDone;

    protected override void OnUpdate(float deltaTime)
    {
        if (mDone) return;
        mDone = true;

        Entity? receiverEntity = Query.ByName("Receiver");
        ReceiverProbeScript? receiver = receiverEntity?.GetScript<ReceiverProbeScript>();
        bool found = receiver != null;
        if (receiver != null) receiver.ReceivedValue = 42f;

        var transform = Entity.Transform;
        transform.Position = new Vector3(found ? 1f : 0f, 0f, 0f);
    }
}
