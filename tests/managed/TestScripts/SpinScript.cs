using System;
using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>Rotates its entity about the world up axis - the managed-backend smoke test.</summary>
public class SpinScript : Script
{
    private int _updates;

    protected override void OnCreate() => Log.Info("SpinScript created");

    protected override void OnUpdate(float deltaTime)
    {
        _updates++;
        var transform = Entity.Transform;
        Quaternion step = Quaternion.CreateFromAxisAngle(Vector3.UnitY, MathF.PI * 0.5f * deltaTime);
        transform.Rotation = step * transform.Rotation;
    }

    protected override void OnDestroy() => Log.Info($"SpinScript destroyed after {_updates} update(s)");
}
