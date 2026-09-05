using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>Exercises [Parameter] fields, the property-application smoke test.</summary>
/// <remarks>
/// Signals whether its authored values arrived before OnCreate ran by writing
/// them into its own Transform, the same convention FindProbeScript uses.
/// </remarks>
public class PropertyProbeScript : Script
{
    [Parameter] public bool FlagValue;
    [Parameter] public int CountValue;
    [Parameter] public float SpeedValue;
    [Parameter] public string LabelValue = "";
    [Parameter] public Vector3 OffsetValue;
    [Parameter] public Entity TargetValue;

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
