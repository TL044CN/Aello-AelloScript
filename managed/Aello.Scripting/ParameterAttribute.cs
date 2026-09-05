namespace Aello;

/// <summary>Mark a Script field as an editable per-entity parameter.</summary>
/// <remarks>The field's initializer is its default value in the editor. Supported types: bool, int, float, string, Vector3, Entity.</remarks>
[System.AttributeUsage(System.AttributeTargets.Field, AllowMultiple = false)]
public sealed class ParameterAttribute : System.Attribute
{
}
