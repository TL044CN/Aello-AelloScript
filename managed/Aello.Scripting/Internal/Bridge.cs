using System;
using System.Collections.Generic;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Runtime.Loader;
using System.Text;

namespace Aello.Internal;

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

    [UnmanagedCallersOnly]
    public static void Initialize(NativeApi* api) => Api = *api;

    [UnmanagedCallersOnly]
    public static int LoadUserAssembly(byte* utf8Path)
    {
        try
        {
            string path = Marshal.PtrToStringUTF8((nint)utf8Path) ?? "";
            // v2: load into the same context the host loaded Aello.Scripting into
            // (an isolated component context - NOT Default), so the game assembly's
            // reference to Aello.Scripting resolves to this same instance. v3 swaps
            // this for a collectible context + an Aello.Scripting resolver, for
            // hot-reload.
            AssemblyLoadContext context =
                AssemblyLoadContext.GetLoadContext(typeof(Bridge).Assembly) ?? AssemblyLoadContext.Default;
            Assembly assembly = context.LoadFromAssemblyPath(path);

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
