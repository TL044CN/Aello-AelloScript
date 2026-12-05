using System;
using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>Stores component refs in fields and uses them on later updates.</summary>
/// <remarks>Scale.x = stored refs are valid. Scale.y = stored refs are invalid. Scale.z = a stale access threw.</remarks>
public class StoredRefProbeScript : Script
{
    private TransformRef mTransform;
    private RigidBodyRef mBody;

    protected override void OnCreate()
    {
        Entity target = Query.ByName("StoredRefTarget")!.Value;
        mTransform = target.Transform;
        mBody = target.GetComponent<RigidBodyRef>();
    }

    protected override void OnUpdate(float deltaTime)
    {
        var result = Entity.Transform;
        if (mTransform.IsValid && mBody.IsValid)
        {
            mTransform.Position = new Vector3(5f, 0f, 0f);
            result.Scale = new Vector3(1f, 0f, 0f);
            return;
        }

        bool invalid = !mTransform.IsValid && !mBody.IsValid;
        bool threw = false;
        try
        {
            mTransform.Position = new Vector3(9f, 0f, 0f);
        }
        catch (InvalidOperationException)
        {
            threw = true;
        }

        result.Scale = new Vector3(result.Scale.X, invalid ? 1f : 0f, threw ? 1f : 0f);
    }
}
