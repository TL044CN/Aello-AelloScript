namespace Aello;

//! @ingroup csharp_entity_components
/// <summary>
/// Implemented by every native component "Ref" wrapper type (<see cref="TransformRef"/>,
/// <see cref="RigidBodyRef"/>, the camera-controller Refs) so <see cref="Entity.GetComponent{T}"/>
/// can construct them generically, the same idea as <c>INumber&lt;TSelf&gt;</c> in
/// the standard library.
/// </summary>
/// <typeparam name="TSelf">The implementing type itself.</typeparam>
public interface INativeComponentRef<TSelf> where TSelf : INativeComponentRef<TSelf>, allows ref struct
{
    /// <summary>Builds a live view of this component type on the given entity.</summary>
    /// <param name="entity">The entity to look the component up on.</param>
    /// <returns>
    /// The view; check its own <c>IsValid</c> before reading/writing through it,
    /// since the entity may not actually have this component.
    /// </returns>
    static abstract TSelf FromEntity(Entity entity);
}
