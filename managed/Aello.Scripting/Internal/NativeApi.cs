using System.Runtime.InteropServices;

namespace Aello.Internal;

/// <summary>
/// Mirror of the native <c>Aello::Script::NativeApi</c> struct: a table of
/// engine function pointers handed to managed code once, at <see cref="Bridge.Initialize"/>.
/// Field order and types must match ManagedApi.hpp exactly.
/// </summary>
[StructLayout(LayoutKind.Sequential)]
public unsafe struct NativeApi
{
    public delegate* unmanaged<void*, ulong, void*> GetTransform;
    public delegate* unmanaged<void*, ulong, void*> GetRigidBody;
    public delegate* unmanaged<int, int> InputKeyHeld;
    public delegate* unmanaged<int, int> InputKeyPressed;
    public delegate* unmanaged<int, int> InputKeyReleased;
    public delegate* unmanaged<float*, void> InputMousePosition;
    public delegate* unmanaged<int, byte*, int, void> Log;
}
