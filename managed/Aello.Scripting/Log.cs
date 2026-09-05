using System.Text;
using Aello.Internal;

namespace Aello;

//! @ingroup csharp_api
/// <summary>Writes to the engine log under the "Script" category.</summary>
public static class Log
{
    /// <summary>Log at trace level.</summary>
    /// <param name="message">The message to write.</param>
    public static void Trace(string message) => Write(0, message);

    /// <summary>Log at debug level.</summary>
    /// <param name="message">The message to write.</param>
    public static void Debug(string message) => Write(1, message);

    /// <summary>Log at info level.</summary>
    /// <param name="message">The message to write.</param>
    public static void Info(string message) => Write(2, message);

    /// <summary>Log at warning level.</summary>
    /// <param name="message">The message to write.</param>
    public static void Warn(string message) => Write(3, message);

    /// <summary>Log at error level.</summary>
    /// <param name="message">The message to write.</param>
    public static void Error(string message) => Write(4, message);

    private static unsafe void Write(int level, string message)
    {
        byte[] utf8 = Encoding.UTF8.GetBytes(message);
        fixed (byte* p = utf8)
        {
            Bridge.Api.Log(level, p, utf8.Length);
        }
    }
}
