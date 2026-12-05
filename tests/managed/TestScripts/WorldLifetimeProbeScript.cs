using System;
using System.Threading;
using Aello;

namespace TestScripts;

/// <summary>Keeps a ref past the life of its world, and uses a ref from a second thread.</summary>
/// <remarks>
/// The first instance stores its Transform. Later instances report: Position.x = 1 if the
/// stored refs are invalid, Position.y = 1 if a second thread access threw, Position.z = 1
/// if a hook thread access works.
/// </remarks>
public class WorldLifetimeProbeScript : Script
{
    private static TransformRef? sStored;
    private static Entity sStoredEntity;
    private bool mChecks;

    protected override void OnCreate()
    {
        if (sStored != null)
        {
            mChecks = true;
            return;
        }

        sStored = Entity.Transform;
        sStoredEntity = Entity;
    }

    protected override void OnUpdate(float deltaTime)
    {
        if (!mChecks) return;

        TransformRef stored = sStored!.Value;
        bool storedInvalid = !stored.IsValid && !sStoredEntity.IsValid;

        TransformRef own = Entity.Transform;
        bool threw = false;
        var thread = new Thread(() =>
        {
            try
            {
                _ = own.Position;
            }
            catch (InvalidOperationException)
            {
                threw = true;
            }
        });
        thread.Start();
        thread.Join();

        own.Position = new System.Numerics.Vector3(storedInvalid ? 1f : 0f, threw ? 1f : 0f, own.IsValid ? 1f : 0f);
    }
}
