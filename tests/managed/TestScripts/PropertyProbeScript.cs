using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>Exercises [Serialized] fields - the property-application smoke test.</summary>
/// <remarks>
/// Signals whether its authored values arrived before OnCreate ran by writing
/// them into its own Transform, the same convention FindProbeScript uses.
/// </remarks>
public class PropertyProbeScript : Script
{
    [Serialized] public bool FlagValue;
    [Serialized] public int CountValue;
    [Serialized] public float SpeedValue;
    [Serialized] public string LabelValue = "";
    [Serialized] public Vector3 OffsetValue;
    [Serialized] public Entity TargetValue;

    protected override void OnCreate()
    {
        var transform = Entity.Transform;
        bool allApplied = FlagValue
            && CountValue == 7
            && SpeedValue > 2.4f && SpeedValue < 2.6f
            && LabelValue == "hello"
            && OffsetValue == new Vector3(1f, 2f, 3f)
            && TargetValue.IsValid;
        transform.Position = new Vector3(allApplied ? 1f : 0f, 0f, 0f);
    }
}
