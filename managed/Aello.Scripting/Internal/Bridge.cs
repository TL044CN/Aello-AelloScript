// Native<->managed interop plumbing, not the scripting API a game script author
// writes against (that's Script/Entity/Input/Log/TransformRef/RigidBodyRef and
// the attributes, in the Aello namespace) - individual entry points below stay
// undocumented on purpose, same reasoning as CLAUDE.md's "trivial private
// helpers don't need doc comments" for the equivalent C++ ABI glue.
#pragma warning disable CS1591

using System;
using System.Collections.Generic;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Runtime.Loader;
using System.Text;

namespace Aello.Internal;

//! @ingroup csharp_api
/// <summary>
/// The native&lt;-&gt;managed dispatch surface. Every entry point is
/// <see cref="UnmanagedCallersOnlyAttribute"/> and resolved by the C++ host via
/// <c>load_assembly_and_get_function_pointer</c> + <c>UNMANAGEDCALLERSONLY_METHOD</c>.
/// </summary>
public static unsafe class Bridge
{
    /// <summary>The engine function-pointer table, valid after <see cref="Initialize"/>.</summary>
    public static NativeApi Api;

    private static readonly Dictionary<string, Type> Behaviors = new(StringComparer.Ordinal);

    /// <summary>
    /// One canonical, de-duplicated name per discovered <see cref="Script"/> subclass
    /// (its <see cref="ScriptNameAttribute"/> name if present, else its short type name),
    /// in discovery order. This is the list an editor picker should show; <see cref="Behaviors"/>
    /// itself holds extra lookup aliases (full name, short name, script name) per type.
    /// </summary>
    private static readonly List<string> BehaviorNames = new();

    /// <summary>
    /// Every <see cref="SerializedAttribute"/>-marked field per discovered
    /// <see cref="Script"/> subclass, in declaration order - what
    /// <see cref="DescribePropertyAt"/>/<see cref="SetPropertyBool"/> and its
    /// siblings look values up in.
    /// </summary>
    private static readonly Dictionary<Type, List<FieldInfo>> SerializedFieldsByType = new();

    /// <summary>
    /// The collectible context the game assembly is currently loaded into, replaced
    /// (old one unloaded) on every <see cref="LoadUserAssembly"/> call so a rebuilt
    /// assembly at the same path is read fresh instead of served from a stale,
    /// already-loaded copy.
    /// </summary>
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

                var serialized = new List<FieldInfo>();
                foreach (FieldInfo field in type.GetFields(BindingFlags.Instance | BindingFlags.Public |
                                                            BindingFlags.NonPublic))
                {
                    if (field.IsDefined(typeof(SerializedAttribute))) serialized.Add(field);
                }
                SerializedFieldsByType[type] = serialized;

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

    /// <summary>
    /// Resolves the game assembly's reference to <c>Aello.Scripting</c> back to the
    /// single instance the host already loaded, instead of letting the collectible
    /// context load a second copy (which would break <see cref="Script"/> type
    /// identity across the boundary).
    /// </summary>
    /// <param name="context">The collectible context requesting the dependency.</param>
    /// <param name="name">The requested assembly's name.</param>
    /// <returns>The already-loaded SDK assembly if it matches, null otherwise.</returns>
    private static Assembly? ResolveAgainstSdk(AssemblyLoadContext context, AssemblyName name)
    {
        Assembly sdk = typeof(Bridge).Assembly;
        return name.Name == sdk.GetName().Name ? sdk : null;
    }

    /// <summary>
    /// Unload the current game context, if any, so the next <see cref="LoadUserAssembly"/>
    /// call gets a clean load. Clears <see cref="Behaviors"/>/<see cref="BehaviorNames"/>
    /// first: as static fields they would otherwise keep rooting the old assembly's
    /// types forever, and the context can never finish unloading while anything still
    /// references them.
    /// </summary>
    private static void UnloadGameContext()
    {
        if (GameContext == null) return;

        Behaviors.Clear();
        BehaviorNames.Clear();
        SerializedFieldsByType.Clear();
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

    /// <summary>The number of distinct behavior names <see cref="BehaviorNames"/> holds.</summary>
    [UnmanagedCallersOnly]
    public static int BehaviorCount() => BehaviorNames.Count;

    /// <summary>
    /// UTF8-encodes <c>BehaviorNames[index]</c> into the caller-owned <paramref name="outUtf8"/>
    /// buffer, truncated to fit <paramref name="outCapacity"/> and null terminated.
    /// </summary>
    /// <param name="index">The behavior's index; valid range is [0, <see cref="BehaviorCount"/>).</param>
    /// <param name="outUtf8">The caller-owned buffer to write into.</param>
    /// <param name="outCapacity">The buffer's size in bytes, including the terminator.</param>
    /// <returns>1 if <paramref name="index"/> was valid and the name was written, 0 otherwise.</returns>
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

    /// <summary>The number of <see cref="SerializedAttribute"/> fields the named behavior declares.</summary>
    /// <param name="utf8BehaviorName">A name resolved by <see cref="IsBehavior"/>.</param>
    /// <returns>The count, or 0 if the name is unknown.</returns>
    [UnmanagedCallersOnly]
    public static int DescribePropertyCount(byte* utf8BehaviorName)
    {
        string name = Marshal.PtrToStringUTF8((nint)utf8BehaviorName) ?? "";
        if (!Behaviors.TryGetValue(name, out Type? type)) return 0;
        return SerializedFieldsByType.TryGetValue(type, out List<FieldInfo>? fields) ? fields.Count : 0;
    }

    /// <summary>Describes one <see cref="SerializedAttribute"/> field, independent of any instance.</summary>
    /// <param name="utf8BehaviorName">A name resolved by <see cref="IsBehavior"/>.</param>
    /// <param name="index">The field's index; valid range is [0, <see cref="DescribePropertyCount"/>).</param>
    /// <param name="outUtf8">Written with the field's name (truncated, null terminated).</param>
    /// <param name="outCapacity">outUtf8's size in bytes, including the terminator.</param>
    /// <param name="outTypeTag">Written with the field's type tag - see ManagedApi.hpp's describePropertyAt().</param>
    /// <returns>1 if the field was described, 0 otherwise (including an unsupported field type).</returns>
    [UnmanagedCallersOnly]
    public static int DescribePropertyAt(byte* utf8BehaviorName, int index, byte* outUtf8, int outCapacity,
                                         int* outTypeTag)
    {
        string name = Marshal.PtrToStringUTF8((nint)utf8BehaviorName) ?? "";
        if (!Behaviors.TryGetValue(name, out Type? type)) return 0;
        if (!SerializedFieldsByType.TryGetValue(type, out List<FieldInfo>? fields)) return 0;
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

    /// <summary>Maps a field's CLR type to the wire type tag ManagedApi.hpp's describePropertyAt() documents.</summary>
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

    /// <summary>The live instance's [Serialized] field named utf8Name, if its type matches expectedType.</summary>
    private static FieldInfo? ResolveSerializedField(Script? script, byte* utf8Name, Type expectedType)
    {
        if (script == null) return null;
        if (!SerializedFieldsByType.TryGetValue(script.GetType(), out List<FieldInfo>? fields)) return null;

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
        FieldInfo? field = ResolveSerializedField(Resolve(handle), utf8Name, typeof(bool));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), value != 0);
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyInt(nint handle, byte* utf8Name, int value)
    {
        FieldInfo? field = ResolveSerializedField(Resolve(handle), utf8Name, typeof(int));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), value);
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyFloat(nint handle, byte* utf8Name, float value)
    {
        FieldInfo? field = ResolveSerializedField(Resolve(handle), utf8Name, typeof(float));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), value);
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyString(nint handle, byte* utf8Name, byte* utf8Value)
    {
        FieldInfo? field = ResolveSerializedField(Resolve(handle), utf8Name, typeof(string));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), Marshal.PtrToStringUTF8((nint)utf8Value) ?? "");
        return 1;
    }

    [UnmanagedCallersOnly]
    public static int SetPropertyVector3(nint handle, byte* utf8Name, float x, float y, float z)
    {
        FieldInfo? field = ResolveSerializedField(Resolve(handle), utf8Name, typeof(System.Numerics.Vector3));
        if (field == null) return 0;
        field.SetValue(Resolve(handle), new System.Numerics.Vector3(x, y, z));
        return 1;
    }

    /// <summary>Sets a live instance's [Serialized] <see cref="Entity"/> field by name.</summary>
    /// <param name="handle">A live handle from <see cref="CreateBehavior"/>.</param>
    /// <param name="utf8Name">The field's name.</param>
    /// <param name="packedEntity">An already-resolved handle: EntityRef properties are authored as a
    /// persistent id but applied as a resolved Entity, see ManagedApi.hpp's setPropertyEntity().</param>
    [UnmanagedCallersOnly]
    public static int SetPropertyEntity(nint handle, byte* utf8Name, ulong packedEntity)
    {
        Script? script = Resolve(handle);
        FieldInfo? field = ResolveSerializedField(script, utf8Name, typeof(Entity));
        if (field == null || script == null) return 0;
        field.SetValue(script, new Entity(packedEntity, script.Entity.Registry));
        return 1;
    }

    [UnmanagedCallersOnly]
    public static nint CreateBehavior(byte* utf8Name, void* registry, ulong entity)
    {
        try
        {
            string name = Marshal.PtrToStringUTF8((nint)utf8Name) ?? "";
            if (!Behaviors.TryGetValue(name, out Type? type)) return 0;
            var script = (Script)Activator.CreateInstance(type)!;
            script.Entity = new Entity(entity, (nint)registry);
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
