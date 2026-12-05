#pragma warning disable CS1591

using System.Runtime.InteropServices;

namespace Aello.Internal;

/// <summary>Table of engine function pointers used by the managed scripting runtime.</summary>
[StructLayout(LayoutKind.Sequential)]
public unsafe struct NativeApi
{
    public delegate* unmanaged<ulong, ulong, void*> GetTransform;
    public delegate* unmanaged<ulong, ulong, void*> GetRigidBody;
    public delegate* unmanaged<ulong, ulong, void*> GetEntity;
    public delegate* unmanaged<ulong, ulong, void*> GetScriptHandle;

    public delegate* unmanaged<ulong, byte*, int, ulong> FindEntityByName;
    public delegate* unmanaged<ulong, ulong, ulong> FindEntityById;
    public delegate* unmanaged<ulong, ulong, ulong> GetEntityId;
    public delegate* unmanaged<ulong, byte*, int, ulong*, int, int> FindEntitiesByTag;
    public delegate* unmanaged<ulong, ulong, byte*, int, void*> GetComponentByTag;

    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float*, int> GetComponentFloatField;
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float, int> SetComponentFloatField;
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, byte*, int, int> GetComponentStringField;
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, byte*, int, int> SetComponentStringField;
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float*, float*, float*, int> GetComponentVector3Field;
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float, float, float, int> SetComponentVector3Field;
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float*, float*, float*, float*, int>
        GetComponentQuatField;
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float, float, float, float, int>
        SetComponentQuatField;

    /// <summary>
    /// Reads a reflected bool field of any registered component, by component
    /// tag + field name. Returns 1 and writes the value (0 or 1) if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, int*, int> GetComponentBoolField;

    /// <summary>Writes a reflected bool field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, int, int> SetComponentBoolField;

    /// <summary>
    /// Reads a reflected int field of any registered component, by component
    /// tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, int*, int> GetComponentIntField;

    /// <summary>Writes a reflected int field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, int, int> SetComponentIntField;

    /// <summary>
    /// Reads a reflected glm::vec2-kind field of any registered component, by
    /// component tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float*, float*, int> GetComponentVector2Field;

    /// <summary>Writes a reflected Vec2 field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float, float, int> SetComponentVector2Field;

    /// <summary>
    /// Reads a reflected glm::vec4-kind field of any registered component, by
    /// component tag + field name. Returns 1 and writes the value if found, 0 otherwise.
    /// </summary>
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float*, float*, float*, float*, int>
        GetComponentVector4Field;

    /// <summary>Writes a reflected Vec4 field of any registered component. Returns 1 if found, 0 otherwise.</summary>
    public delegate* unmanaged<ulong, ulong, byte*, int, byte*, int, float, float, float, float, int>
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

    /// <summary>Queue an entity for destruction after this frame's script and physics work.</summary>
    public delegate* unmanaged<ulong, ulong, void> DestroyEntity;

    /// <summary>Queue a retint of an entity's renderable to a linear RGB multiplier.</summary>
    public delegate* unmanaged<ulong, ulong, float, float, float, void> RenderSetTint;

    /// <summary>Queue a switch of an entity's renderable to frame N of its material's atlas Line.</summary>
    public delegate* unmanaged<ulong, ulong, int, void> RenderSetMaterialFrame;
}
