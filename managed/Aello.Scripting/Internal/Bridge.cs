#pragma warning disable CS1591

using System;
using System.Collections.Generic;
using System.Globalization;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Runtime.Loader;
using System.Text;

namespace Aello.Internal;

public static unsafe class Bridge
{
    public static NativeApi Api;

    private static readonly Dictionary<string, Type> Behaviors = new(StringComparer.Ordinal);

    private static readonly List<string> BehaviorNames = new();

    private static readonly Dictionary<Type, List<FieldInfo>> ParameterFieldsByType = new();

    private static readonly Dictionary<Type, object> ParameterDefaultsByType = new();

    private static AssemblyLoadContext? GameContext;

    [UnmanagedCallersOnly]
    public static void Initialize(NativeApi* api) => Api = *api;

    [UnmanagedCallersOnly]
    public static int LoadUserAssembly(byte* utf8Path)
    {
        try
        {
            string path = Marshal.PtrToStringUTF8((nint)utf8Path) ?? "";

            UnloadGameContext();
            var context = new AssemblyLoadContext("AelloGameScripts", isCollectible: true);
            context.Resolving += ResolveAgainstSdk;
            Assembly assembly = context.LoadFromAssemblyPath(path);
            GameContext = context;

            Behaviors.Clear();
            BehaviorNames.Clear();
            int count = 0;
            foreach (Type type in assembly.GetTypes())
            {
                if (type.IsAbstract || !typeof(Script).IsAssignableFrom(type)) continue;
                Behaviors[type.FullName!] = type;
                Behaviors.TryAdd(type.Name, type);
                ScriptNameAttribute? named = type.GetCustomAttribute<ScriptNameAttribute>();
                if (named != null) Behaviors[named.Name] = type;
                BehaviorNames.Add(named?.Name ?? type.Name);

                var parameterFields = new List<FieldInfo>();
                foreach (FieldInfo field in type.GetFields(BindingFlags.Instance | BindingFlags.Public |
                                                            BindingFlags.NonPublic))
                {
                    if (field.IsDefined(typeof(ParameterAttribute))) parameterFields.Add(field);
                }
                ParameterFieldsByType[type] = parameterFields;
                if (parameterFields.Count > 0)
                {
                    object? instance = Activator.CreateInstance(type);
                    if (instance != null) ParameterDefaultsByType[type] = instance;
                }

                count++;
            }
            return count;
        }
        catch (Exception e)
        {
            LogException("LoadUserAssembly", e);
            return -1;
        }
    }

    private static Assembly? ResolveAgainstSdk(AssemblyLoadContext context, AssemblyName name)
    {
        Assembly sdk = typeof(Bridge).Assembly;
        return name.Name == sdk.GetName().Name ? sdk : null;
    }

    private static void UnloadGameContext()
    {
        if (GameContext == null) return;

        Behaviors.Clear();
        BehaviorNames.Clear();
        ParameterFieldsByType.Clear();
        ParameterDefaultsByType.Clear();
        AssemblyLoadContext previous = GameContext;
        GameContext = null;
        previous.Unload();

        // Best-effort nudge, not a correctness requirement; the new load below
        // doesn't depend on this finishing.
        for (int i = 0; i < 8; i++)
        {
            GC.Collect();
            GC.WaitForPendingFinalizers();
        }
    }

    [UnmanagedCallersOnly]
    public static int IsBehavior(byte* utf8Name)
    {
        string name = Marshal.PtrToStringUTF8((nint)utf8Name) ?? "";
        return Behaviors.ContainsKey(name) ? 1 : 0;
    }

    [UnmanagedCallersOnly]
    public static int BehaviorCount() => BehaviorNames.Count;

    [UnmanagedCallersOnly]
    public static int BehaviorNameAt(int index, byte* outUtf8, int outCapacity)
    {
        if (index < 0 || index >= BehaviorNames.Count || outCapacity <= 0) return 0;

        byte[] bytes = Encoding.UTF8.GetBytes(BehaviorNames[index]);
        int n = Math.Min(bytes.Length, outCapacity - 1);
        for (int i = 0; i < n; i++) outUtf8[i] = bytes[i];
        outUtf8[n] = 0;
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int DescribePropertyCount(byte* utf8BehaviorName)
    {
        string name = Marshal.PtrToStringUTF8((nint)utf8BehaviorName) ?? "";
        if (!Behaviors.TryGetValue(name, out Type? type)) return 0;
        return ParameterFieldsByType.TryGetValue(type, out List<FieldInfo>? fields) ? fields.Count : 0;
    }

    [UnmanagedCallersOnly]
    public static int DescribePropertyAt(byte* utf8BehaviorName, int index, byte* outUtf8, int outCapacity,
                                         int* outTypeTag)
    {
        string name = Marshal.PtrToStringUTF8((nint)utf8BehaviorName) ?? "";
        if (!Behaviors.TryGetValue(name, out Type? type)) return 0;
        if (!ParameterFieldsByType.TryGetValue(type, out List<FieldInfo>? fields)) return 0;
        if (index < 0 || index >= fields.Count || outCapacity <= 0) return 0;

        FieldInfo field = fields[index];
        int? tag = PropertyTypeTagOf(field.FieldType);
        if (tag == null) return 0;

        byte[] bytes = Encoding.UTF8.GetBytes(field.Name);
        int n = Math.Min(bytes.Length, outCapacity - 1);
        for (int i = 0; i < n; i++) outUtf8[i] = bytes[i];
        outUtf8[n] = 0;
        *outTypeTag = tag.Value;
        return 1;
    }

    private static int? PropertyTypeTagOf(Type fieldType)
    {
        if (fieldType == typeof(bool)) return 0;
        if (fieldType == typeof(int)) return 1;
        if (fieldType == typeof(float)) return 2;
        if (fieldType == typeof(string)) return 3;
        if (fieldType == typeof(System.Numerics.Vector3)) return 4;
        if (fieldType == typeof(Entity)) return 5;
        return null;
    }

    [UnmanagedCallersOnly]
    public static int DescribeParameterDefault(byte* utf8BehaviorName, int index, byte* outUtf8, int outCapacity)
    {
        string name = Marshal.PtrToStringUTF8((nint)utf8BehaviorName) ?? "";
        if (!Behaviors.TryGetValue(name, out Type? type)) return 0;
        if (!ParameterFieldsByType.TryGetValue(type, out List<FieldInfo>? fields)) return 0;
        if (index < 0 || index >= fields.Count || outCapacity <= 0) return 0;
        if (!ParameterDefaultsByType.TryGetValue(type, out object? defaultInstance)) return 0;

        FieldInfo field = fields[index];
        string? text = StringifyDefault(field.FieldType, field.GetValue(defaultInstance));
        if (text == null) return 0;

        byte[] bytes = Encoding.UTF8.GetBytes(text);
        int n = Math.Min(bytes.Length, outCapacity - 1);
        for (int i = 0; i < n; i++) outUtf8[i] = bytes[i];
        outUtf8[n] = 0;
        return 1;
    }

    private static string? StringifyDefault(Type fieldType, object? value)
    {
        if (fieldType == typeof(bool)) return (bool)(value ?? false) ? "true" : "false";
        if (fieldType == typeof(int)) return ((int)(value ?? 0)).ToString(CultureInfo.InvariantCulture);
        if (fieldType == typeof(float)) return ((float)(value ?? 0f)).ToString(CultureInfo.InvariantCulture);
        if (fieldType == typeof(string)) return (string?)value ?? "";
        if (fieldType == typeof(System.Numerics.Vector3))
        {
            var v = (System.Numerics.Vector3)(value ?? System.Numerics.Vector3.Zero);
            return string.Create(CultureInfo.InvariantCulture, $"{v.X} {v.Y} {v.Z}");
        }
        if (fieldType == typeof(Entity)) return "";
        return null;
    }

    private static FieldInfo? ResolveParameterField(Script? script, byte* utf8Name, Type expectedType)
    {
        if (script == null) return null;
        if (!ParameterFieldsByType.TryGetValue(script.GetType(), out List<FieldInfo>? fields)) return null;

        string name = Marshal.PtrToStringUTF8((nint)utf8Name) ?? "";
        foreach (FieldInfo field in fields)
        {
            if (field.Name == name && field.FieldType == expectedType) return field;
        }
        return null;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyBool(nint handle, byte* utf8Name, int value)
    {
        FieldInfo? field = ResolveParameterField(Resolve(handle), utf8Name, typeof(bool));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), value != 0);
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyInt(nint handle, byte* utf8Name, int value)
    {
        FieldInfo? field = ResolveParameterField(Resolve(handle), utf8Name, typeof(int));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), value);
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyFloat(nint handle, byte* utf8Name, float value)
    {
        FieldInfo? field = ResolveParameterField(Resolve(handle), utf8Name, typeof(float));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), value);
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyString(nint handle, byte* utf8Name, byte* utf8Value)
    {
        FieldInfo? field = ResolveParameterField(Resolve(handle), utf8Name, typeof(string));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), Marshal.PtrToStringUTF8((nint)utf8Value) ?? "");
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyVector3(nint handle, byte* utf8Name, float x, float y, float z)
    {
        FieldInfo? field = ResolveParameterField(Resolve(handle), utf8Name, typeof(System.Numerics.Vector3));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), new System.Numerics.Vector3(x, y, z));
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyEntity(nint handle, byte* utf8Name, ulong packedEntity)
    {
        Script? script = Resolve(handle);
        FieldInfo? field = ResolveParameterField(script, utf8Name, typeof(Entity));
        if (field == null || script == null) return 0;
        field.SetValue(script, new Entity(packedEntity, script.Entity.Registry));
        return 1;
    }

    [UnmanagedCallersOnly]
    public static nint CreateBehavior(byte* utf8Name, ulong world, ulong entity)
    {
        try
        {
            ScriptThread.Claim();
            string name = Marshal.PtrToStringUTF8((nint)utf8Name) ?? "";
            if (!Behaviors.TryGetValue(name, out Type? type)) return 0;
            var script = (Script)Activator.CreateInstance(type)!;
            script.Entity = new Entity(entity, world);
            return GCHandle.ToIntPtr(GCHandle.Alloc(script));
        }
        catch (Exception e)
        {
            LogException("CreateBehavior", e);
            return 0;
        }
    }

    [UnmanagedCallersOnly]
    public static void InvokeCreate(nint handle) => Guard(handle, "OnCreate", static s => s.InvokeCreate());

    [UnmanagedCallersOnly]
    public static void InvokeUpdate(nint handle, float deltaTime, float time)
    {
        Script? s = Resolve(handle);
        if (s == null) return;
        try
        {
            s.Time = time;
            s.InvokeUpdate(deltaTime);
        }
        catch (Exception e)
        {
            LogException("OnUpdate", e);
        }
    }

    [UnmanagedCallersOnly]
    public static void InvokeCollision(nint handle, ulong other)
    {
        Script? s = Resolve(handle);
        if (s == null) return;
        try
        {
            s.InvokeCollision(new Entity(other, s.Entity.Registry));
        }
        catch (Exception e)
        {
            LogException("OnCollision", e);
        }
    }

    [UnmanagedCallersOnly]
    public static void InvokeDestroy(nint handle) => Guard(handle, "OnDestroy", static s => s.InvokeDestroy());

    [UnmanagedCallersOnly]
    public static void ReleaseBehavior(nint handle)
    {
        if (handle == 0) return;
        GCHandle gc = GCHandle.FromIntPtr(handle);
        if (gc.IsAllocated) gc.Free();
    }

    private static Script? Resolve(nint handle)
    {
        ScriptThread.Claim();
        if (handle == 0) return null;
        return GCHandle.FromIntPtr(handle).Target as Script;
    }

    private static void Guard(nint handle, string hook, Action<Script> action)
    {
        Script? s = Resolve(handle);
        if (s == null) return;
        try
        {
            action(s);
        }
        catch (Exception e)
        {
            LogException(hook, e);
        }
    }

    private static void LogException(string where, Exception e)
    {
        try
        {
            Log.Error($"{where}: {e.GetType().Name}: {e.Message}");
        }
        catch
        {
            // logging must never throw out of an unmanaged callback
        }
    }
}
