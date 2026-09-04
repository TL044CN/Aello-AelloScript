using System.Numerics;
using Aello;

namespace TestScripts;

/// <summary>Exercises Query.ByName()/ById()/ByTag() and Entity.IsValid/Id, the entity-lookup smoke test.</summary>
/// <remarks>
/// Signals results through its own Transform (Position.x = 1 if a live "Target" entity
/// was found by name, Position.y = 1 if a lookup for a nonexistent name correctly
/// returned null, Position.z = 1 if the same entity also resolved by its persistent
/// id, Scale.x = the number of entities Query.ByTag() found) rather than a field the
/// C++ test harness can't yet read back; see the Serialized property work for a
/// generic way to do that.
/// </remarks>
public class FindProbeScript : Script
{
    protected override void OnCreate()
    {
        var transform = Entity.Transform;

        Entity? target = Query.ByName("Target");
        bool foundValidTarget = target.HasValue && target.Value.IsValid;

        Entity? missing = Query.ByName("NoSuchEntityAtAll");
        bool missingLookupWasNull = missing is null;

        bool foundById = false;
        if (target.HasValue && target.Value.Id != 0)
        {
            Entity? byId = Query.ById(target.Value.Id);
            foundById = byId.HasValue && byId.Value.Equals(target.Value);
        }

        var byTag = Query.ByTag("probe-tag");

        transform.Position = new Vector3(foundValidTarget ? 1f : 0f, missingLookupWasNull ? 1f : 0f, foundById ? 1f : 0f);
        transform.Scale = new Vector3(byTag.Count, 1f, 1f);
    }
}
