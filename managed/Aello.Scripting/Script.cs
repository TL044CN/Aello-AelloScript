using Aello.Internal;

namespace Aello;

//! @ingroup csharp_entity_systems
/// <summary>
/// Base class for every C# gameplay behavior. Attach one to an entity by putting
/// its type name in the entity's <c>Script</c> component.
/// </summary>
public abstract class Script
{
    /// <summary>The entity this behavior is attached to.</summary>
    public Entity Entity { get; internal set; }

    /// <summary>Seconds the script system has been running this play session.</summary>
    public float Time { get; internal set; }

    /// <summary>Looks up other entities in the same world by id, name, or tag. See <see cref="Aello.Query"/>.</summary>
    protected Query Query => new Query(Entity.Registry);

    /// <summary>Called once, before the first <see cref="OnUpdate"/>.</summary>
    protected virtual void OnCreate() { }

    /// <summary>Called every playing frame, before physics steps.</summary>
    /// <param name="deltaTime">Seconds since the last update.</param>
    protected virtual void OnUpdate(float deltaTime) { }

    /// <summary>Called after the physics step for each contact this entity is in.</summary>
    /// <param name="other">The other entity in the contact.</param>
    protected virtual void OnCollision(Entity other) { }

    /// <summary>Called when the component/entity is removed, or play stops.</summary>
    protected virtual void OnDestroy() { }

    internal void InvokeCreate() => OnCreate();
    internal void InvokeUpdate(float deltaTime) => OnUpdate(deltaTime);
    internal void InvokeCollision(Entity other) => OnCollision(other);
    internal void InvokeDestroy() => OnDestroy();
}

/// <summary>
/// Optional: give a <see cref="Script"/> subclass a stable name to reference it
/// by, independent of its namespace/type name.
/// </summary>
[System.AttributeUsage(System.AttributeTargets.Class, AllowMultiple = false)]
public sealed class ScriptNameAttribute : System.Attribute
{
    /// <summary>The stable name the entity's Script component's picker shows.</summary>
    public string Name { get; }

    /// <param name="name">The stable name to use instead of the type's own name.</param>
    public ScriptNameAttribute(string name) => Name = name;
}
