namespace Aello;

//! @ingroup csharp_api
/// <summary>
/// Marks a <see cref="Script"/> subclass field as an authored, per-entity
/// value editable in the Aello Editor's Inspector. Supported field types:
/// <see cref="bool"/>, <see cref="int"/>, <see cref="float"/>,
/// <see cref="string"/>, <see cref="System.Numerics.Vector3"/>, and
/// <see cref="Entity"/> (shown as a picker resolved by name; see
/// <see cref="Script.Query"/>).
/// </summary>
/// <remarks>
/// Applied once, right after the instance is created and before
/// <see cref="Script.OnCreate"/> runs - see <c>ManagedBehavior::onCreate()</c>
/// on the native side.
/// </remarks>
[System.AttributeUsage(System.AttributeTargets.Field, AllowMultiple = false)]
public sealed class SerializedAttribute : System.Attribute
{
}
