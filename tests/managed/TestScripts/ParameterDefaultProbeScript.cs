using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>[Parameter] fields with real initializers, for the default-seeding test.</summary>
public class ParameterDefaultProbeScript : Script
{
    [Parameter] public bool Flag = true;
    [Parameter] public int Count = 5;
    [Parameter] public float Speed = 3.5f;
    [Parameter] public string Label = "hi";
    [Parameter] public Vector3 Offset = new Vector3(1f, 2f, 3f);
    [Parameter] public Entity Target;
}
