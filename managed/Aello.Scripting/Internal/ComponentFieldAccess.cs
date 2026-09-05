using System;
using System.Text;
using System.Numerics;

namespace Aello.Internal;

//! @ingroup csharp_api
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

    /// <summary>Reads a glm::quat-kind reflected field (e.g. Transform's own orientation) in one native call.</summary>
    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static unsafe Quaternion GetQuaternion(Entity entity, string tag, string field)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        float x, y, z, w;
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.GetComponentQuatField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                  fieldPtr, fieldUtf8.Length, &x, &y, &z, &w);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to read");
        return new Quaternion(x, y, z, w);
    }

    /// <summary>Writes a glm::quat-kind reflected field in one native call.</summary>
    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static unsafe void SetQuaternion(Entity entity, string tag, string field, Quaternion value)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.SetComponentQuatField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                  fieldPtr, fieldUtf8.Length, value.X, value.Y, value.Z, value.W);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to write");
    }

    /// <summary>Reads a glm::vec3-kind reflected field in one native call.</summary>
    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static unsafe Vector3 GetVector3(Entity entity, string tag, string field)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        float x, y, z;
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.GetComponentVector3Field(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                     fieldPtr, fieldUtf8.Length, &x, &y, &z);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to read");
        return new Vector3(x, y, z);
    }

    /// <summary>Writes a glm::vec3-kind reflected field in one native call.</summary>
    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static unsafe void SetVector3(Entity entity, string tag, string field, Vector3 value)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.SetComponentVector3Field(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                     fieldPtr, fieldUtf8.Length, value.X, value.Y, value.Z);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to write");
    }

    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static bool GetBool(Entity entity, string tag, string field)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int value, ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.GetComponentBoolField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                  fieldPtr, fieldUtf8.Length, &value);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to read");
        return value != 0;
    }

    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static void SetBool(Entity entity, string tag, string field, bool value)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.SetComponentBoolField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                  fieldPtr, fieldUtf8.Length, value ? 1 : 0);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to write");
    }

    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static int GetInt(Entity entity, string tag, string field)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int value, ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.GetComponentIntField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                 fieldPtr, fieldUtf8.Length, &value);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to read");
        return value;
    }

    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static void SetInt(Entity entity, string tag, string field, int value)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.SetComponentIntField(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                 fieldPtr, fieldUtf8.Length, value);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to write");
    }

    /// <summary>Reads a glm::vec2-kind reflected field in one native call.</summary>
    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static unsafe Vector2 GetVector2(Entity entity, string tag, string field)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        float x, y;
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.GetComponentVector2Field(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                     fieldPtr, fieldUtf8.Length, &x, &y);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to read");
        return new Vector2(x, y);
    }

    /// <summary>Writes a glm::vec2-kind reflected field in one native call.</summary>
    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static unsafe void SetVector2(Entity entity, string tag, string field, Vector2 value)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.SetComponentVector2Field(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                     fieldPtr, fieldUtf8.Length, value.X, value.Y);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to write");
    }

    /// <summary>Reads a glm::vec4-kind reflected field in one native call.</summary>
    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static unsafe Vector4 GetVector4(Entity entity, string tag, string field)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        float x, y, z, w;
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.GetComponentVector4Field(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                     fieldPtr, fieldUtf8.Length, &x, &y, &z, &w);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to read");
        return new Vector4(x, y, z, w);
    }

    /// <summary>Writes a glm::vec4-kind reflected field in one native call.</summary>
    /// <exception cref="InvalidOperationException">The entity has no such component or field.</exception>
    public static unsafe void SetVector4(Entity entity, string tag, string field, Vector4 value)
    {
        byte[] tagUtf8 = Encoding.UTF8.GetBytes(tag);
        byte[] fieldUtf8 = Encoding.UTF8.GetBytes(field);
        int ok;
        fixed (byte* tagPtr = tagUtf8)
        fixed (byte* fieldPtr = fieldUtf8)
        {
            ok = Bridge.Api.SetComponentVector4Field(entity.Registry.ToPointer(), entity.Packed, tagPtr, tagUtf8.Length,
                                                     fieldPtr, fieldUtf8.Length, value.X, value.Y, value.Z, value.W);
        }
        if (ok == 0) throw new InvalidOperationException($"Entity has no {tag}.{field} to write");
    }
}
