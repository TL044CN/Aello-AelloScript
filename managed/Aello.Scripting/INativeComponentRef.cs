namespace Aello;

/// <summary>Base type for native component wrapper types.</summary>
/// <typeparam name="TSelf">The implementing type itself.</typeparam>
public interface INativeComponentRef<TSelf> where TSelf : INativeComponentRef<TSelf>, allows ref struct
{
    /// <summary>Get a live view of this component on an entity.</summary>
    /// <param name="entity">The entity to look the component up on.</param>
    /// <returns>The view. Check its own IsValid property before use, since the entity may not have this component.</returns>
    static abstract TSelf FromEntity(Entity entity);
}
