using Aello;

namespace TestScripts;

/// <summary>Calls <see cref="Script.Destroy()"/> on itself from OnCreate; the queued request
/// should land in the native SceneCommands channel for the play-session owner to drain.</summary>
public class DestroyProbeScript : Script
{
    protected override void OnCreate()
    {
        Destroy();
    }
}
