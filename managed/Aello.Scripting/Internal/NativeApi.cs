// Native<->managed interop plumbing, not the scripting API a game script author
// writes against - see Bridge.cs's own file-header comment for why the
// individual fields below aren't all individually documented.
#pragma warning disable CS1591

using System.Runtime.InteropServices;

namespace Aello.Internal;

//! @ingroup csharp_api
/// <summary>
/// Mirror of the native <c>Aello::Script::NativeApi</c> struct: a table of
/// engine function pointers handed to managed code once, at <see cref="Bridge.Initialize"/>.
/// Field order and types must match ManagedApi.hpp exactly.
/// </summary>
[StructLayout(LayoutKind.Sequential)]
public unsafe struct NativeApi
{
    /// <summary>The entity's Transform, or null if it has none.</summary>
    public delegate* unmanaged<void*, ulong, void*> GetTransform;

    /// <summary>The entity's RigidBody, or null if it has none.</summary>
    public delegate* unmanaged<void*, ulong, void*> GetRigidBody;

    /// <summary>A non-null (opaque) sentinel if the entity is alive, null otherwise.</summary>
    public delegate* unmanaged<void*, ulong, void*> GetEntity;

    /// <summary>The entity's currently-live managed Script instance's GCHandle, or null if none.</summary>
    public delegate* unmanaged<void*, ulong, void*> GetScriptHandle;

    /// <summary>
    /// Looks up an entity by its authored name (requires a NameComponent). Takes
    /// the UTF-8 name bytes and their length (not null terminated). Returns the
    /// packed handle, or <see cref="Entity.InvalidPacked"/> if no entity
    /// currently has that name.
    /// </summary>
    public delegate* unmanaged<void*, byte*, int, ulong> FindEntityByName;

    /// <summary>
    /// Looks up an entity by its persistent id (stable across saves/reloads,
    /// always assigned, unlike a name). Returns the packed handle, or
    /// <see cref="Entity.InvalidPacked"/> if no entity currently has that id.
    /// </summary>
    public delegate* unmanaged<void*, ulong, ulong> FindEntityById;

    /// <summary>An entity's persistent id, or 0 if it has none.</summary>
    public delegate* unmanaged<void*, ulong, ulong> GetEntityId;

    /// <summary>
    /// Looks up every entity with a tag (requires a TagComponent whose
    /// space-separated tags include it). Takes the UTF-8 tag bytes and their
    /// length (not null terminated), a caller-owned output buffer of packed
    /// handles, and that buffer's capacity. Returns the total match count
    /// (may exceed the buffer's capacity; only that many were written).
    /// </summary>
    public delegate* unmanaged<void*, byte*, int, ulong*, int, int> FindEntitiesByTag;

    /// <summary>
    /// A live pointer to a registered component by its registry tag name
    /// (e.g. "Transform"/"RigidBody"), or null if the tag is unknown or the
    /// entity doesn't have that component. Only valid for the duration of the
    /// call it was fetched in; never cache it.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, void*> GetComponentByTag;

    /// <summary>
    /// Reads a reflected float field of any registered component, by
    /// component tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float*, int> GetComponentFloatField;

    /// <summary>Writes a reflected float field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float, int> SetComponentFloatField;

    /// <summary>
    /// Reads a reflected string field of any registered component, into a
    /// caller-owned buffer (truncated, null terminated). Returns 1 if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, byte*, int, int> GetComponentStringField;

    /// <summary>Writes a reflected string field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, byte*, int, int> SetComponentStringField;

    /// <summary>
    /// Reads a reflected glm::vec3-kind field of any registered component, by
    /// component tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float*, float*, float*, int> GetComponentVector3Field;

    /// <summary>Writes a reflected Vec3 field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float, float, float, int> SetComponentVector3Field;

    /// <summary>
    /// Reads a reflected glm::quat-kind field of any registered component, by
    /// component tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float*, float*, float*, float*, int>
        GetComponentQuatField;

    /// <summary>Writes a reflected Quat field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float, float, float, float, int>
        SetComponentQuatField;

    /// <summary>
    /// Reads a reflected bool field of any registered component, by component
    /// tag + field name. Returns 1 and writes the value (0 or 1) if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, int*, int> GetComponentBoolField;

    /// <summary>Writes a reflected bool field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, int, int> SetComponentBoolField;

    /// <summary>
    /// Reads a reflected int field of any registered component, by component
    /// tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, int*, int> GetComponentIntField;

    /// <summary>Writes a reflected int field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, int, int> SetComponentIntField;

    /// <summary>
    /// Reads a reflected glm::vec2-kind field of any registered component, by
    /// component tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float*, float*, int> GetComponentVector2Field;

    /// <summary>Writes a reflected Vec2 field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float, float, int> SetComponentVector2Field;

    /// <summary>
    /// Reads a reflected glm::vec4-kind field of any registered component, by
    /// component tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float*, float*, float*, float*, int>
        GetComponentVector4Field;

    /// <summary>Writes a reflected Vec4 field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<void*, ulong, byte*, int, byte*, int, float, float, float, float, int>
        SetComponentVector4Field;

    public delegate* unmanaged<int, int> InputKeyHeld;
    public delegate* unmanaged<int, int> InputKeyPressed;
    public delegate* unmanaged<int, int> InputKeyReleased;
    public delegate* unmanaged<float*, void> InputMousePosition;
    public delegate* unmanaged<int, byte*, int, void> Log;

    /// <summary>Play a clip once through the engine's AudioSystem (UTF-8 clip id + length, then volume).</summary>
    public delegate* unmanaged<byte*, int, float, void> AudioPlayOneShot;

    /// <summary>Start looping a clip; returns a voice handle (0 on failure) for the Audio*Voice pointers.</summary>
    public delegate* unmanaged<byte*, int, float, ulong> AudioPlayLooping;

    /// <summary>Stop and discard a looping voice from <see cref="AudioPlayLooping"/>.</summary>
    public delegate* unmanaged<ulong, void> AudioStopVoice;

    /// <summary>Pause a looping voice in place.</summary>
    public delegate* unmanaged<ulong, void> AudioPauseVoice;

    /// <summary>Resume a voice paused with <see cref="AudioPauseVoice"/>.</summary>
    public delegate* unmanaged<ulong, void> AudioResumeVoice;

    /// <summary>Change a looping voice's volume live.</summary>
    public delegate* unmanaged<ulong, float, void> AudioSetVoiceVolume;

    /// <summary>Fill a caller-owned buffer (numBins, 2-128) with the current spectrum; returns bins written.</summary>
    public delegate* unmanaged<float*, int, int> AudioSpectrum;
}
