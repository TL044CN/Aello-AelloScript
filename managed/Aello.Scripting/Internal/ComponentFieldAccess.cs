using System;
using System.Text;

namespace Aello.Internal;

/// <summary>
/// Shared UTF-8 marshaling for the generic get/setComponent*Field native calls -
/// used by the camera-controller Ref types, whose fields aren't safe to overlay
/// directly the way <see cref="Aello.TransformRef"/>/<see cref="Aello.RigidBodyRef"/> do,
/// since their component also has a <c>std::string</c> field.
/// </summary>
public static unsafe class ComponentFieldAccess
{
    /// <summary>The longest value a string field read through this path will return (truncated beyond that).</summary>
    private const int ceStringFieldCapacity = 128;

    /// <summary>Whether `entity` currently has the named component at all.</summary>
    public static bool HasComponent(Entity entity, string tag)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        fixed (byte* tagPtr = tagUtf8)
        {
            return Bridge.Api.GetComponentByTag(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length) != null;
        }
    }

    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static float GetFloat(Entity entity, string tag, string field)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        float value;
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.GetComponentFloatField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                   fieldPtr, fieldUtf8.Length, &value);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to read");
        return value;
    }

    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static void SetFloat(Entity entity, string tag, string field, float value)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.SetComponentFloatField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                   fieldPtr, fieldUtf8.Length, value);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to write");
    }

    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static string GetString(Entity entity, string tag, string field)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        byte* buffer = stackalloc byte[ceStringFieldCapacity];
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.GetComponentStringField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                     fieldPtr, fieldUtf8.Length, buffer, ceStringFieldCapacity);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to read");
        return Encoding.UTF8.GetString(buffer, new ReadOnlySpan<byte>(buffer, ceStringFieldCapacity).IndexOf((byte)0));
    }

    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static void SetString(Entity entity, string tag, string field, string value)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        byte[] valueUtf8 = Encoding.UTF8.GetBytes(value);
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        fixed (byte* valuePtr = valueUtf8)
        {
            ok = Bridge.Api.SetComponentStringField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                     fieldPtr, fieldUtf8.Length, valuePtr, valueUtf8.Length);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to write");
    }
}
