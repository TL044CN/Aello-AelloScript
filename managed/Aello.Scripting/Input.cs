using System.Numerics;
using Aello.Internal;

namespace Aello;

//! @ingroup csharp_api
/// <summary>Polled keyboard/mouse state. Key codes are raw GLFW values (see <see cref="Key"/>).</summary>
public static class Input
{
    /// <summary>Whether a key is currently held down.</summary>
    /// <param name="key">A GLFW key code; see <see cref="Key"/>.</param>
    public static unsafe bool KeyHeld(int key) => Bridge.Api.InputKeyHeld(key) != 0;

    /// <summary>Whether a key was pressed this frame.</summary>
    /// <param name="key">A GLFW key code; see <see cref="Key"/>.</param>
    public static unsafe bool KeyPressed(int key) => Bridge.Api.InputKeyPressed(key) != 0;

    /// <summary>Whether a key was released this frame.</summary>
    /// <param name="key">A GLFW key code; see <see cref="Key"/>.</param>
    public static unsafe bool KeyReleased(int key) => Bridge.Api.InputKeyReleased(key) != 0;

    /// <summary>The mouse cursor's current position, in window pixels.</summary>
    public static unsafe Vector2 MousePosition
    {
        get
        {
            float* xy = stackalloc float[2];
            Bridge.Api.InputMousePosition(xy);
            return new Vector2(xy[0], xy[1]);
        }
    }
}

//! @ingroup csharp_api
/// <summary>GLFW key codes, mirroring AelloScript's native BuiltinBehaviors.cpp.</summary>
public sealed class Key
{
    private Key() { }

    /// <summary>The Space bar.</summary>
    public const int Space = 32;

    /// <summary>A letter key (A-Z), by its GLFW key code.</summary>
    public const int A = 65, B = 66, C = 67, D = 68, E = 69, F = 70, G = 71, H = 72, I = 73;
    /// <summary>A letter key (A-Z), by its GLFW key code.</summary>
    public const int J = 74, K = 75, L = 76, M = 77, N = 78, O = 79, P = 80, Q = 81, R = 82;
    /// <summary>A letter key (A-Z), by its GLFW key code.</summary>
    public const int S = 83, T = 84, U = 85, V = 86, W = 87, X = 88, Y = 89, Z = 90;

    /// <summary>An arrow key.</summary>
    public const int Right = 262, Left = 263, Down = 264, Up = 265;

    /// <summary>Enter/Return, Escape, Tab, or Left Shift.</summary>
    public const int Enter = 257, Escape = 256, Tab = 258, LeftShift = 340;
}
