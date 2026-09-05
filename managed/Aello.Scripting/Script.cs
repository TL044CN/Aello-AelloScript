using Aello.Internal;

namespace Aello;

/// <summary>Base class for a gameplay behavior attached to an entity.</summary>
public abstract class Script
{
    /// <summary>The entity this behavior is attached to.</summary>
    public Entity Entity { get; internal set; }

    /// <summary>Seconds the script system has been running this play session.</summary>
    public float Time { get; internal set; }

    /// <summary>Looks up other entities in the same world by id, name, or tag. See <see cref="Aello.Query"/>.</summary>
    protected Query Query => new Query(Entity.Registry);

    /// <summary>Queue this script's entity for destruction.</summary>
    /// <remarks>The entity is destroyed after the current physics step. OnDestroy still runs.</remarks>
    protected void Destroy() => Entity.Destroy();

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

/// <summary>Assign a stable name to a Script subclass.</summary>
/// <remarks>This name is shown in the entity inspector instead of the type name.</remarks>
[System.AttributeUsage(System.AttributeTargets.Class, AllowMultiple = false)]
public sealed class ScriptNameAttribute : System.Attribute
{
    /// <summary>The assigned script name.</summary>
    public string Name { get; }

    /// <param name="name">The name to use in the editor.</param>
    public ScriptNameAttribute(string name) => Name = name;
}
