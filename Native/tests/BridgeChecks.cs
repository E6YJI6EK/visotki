using System;
using System.Runtime.InteropServices;
using Visotki;

internal static class BridgeChecks
{
    private static void Check(bool test, string note)
    {
        if (!test) throw new Exception(note);
    }

    private static int Main()
    {
        int inputBytes = Marshal.SizeOf<Core.Input>(), frameBytes = Marshal.SizeOf<Core.Frame>();
        Check(Core.vt_check(3, inputBytes, frameBytes) == 1, "ABI mismatch");
        Check(Core.vt_check(1, inputBytes, frameBytes) == 0, "wrong protocol accepted");
        IntPtr g = Core.vt_create();
        try
        {
            Core.vt_profile(g, new[] { 95, 98, 99, 85, 84, 83 }, 1, 1);
            Check(Core.vt_best(g, 1) == 98, "profile");
            Check(Marshal.PtrToStringAnsi(Core.vt_audio(0)) == "Audio/rescue.wav", "clip index");
            for (int i = 1; i <= 6; ++i)
            {
                var menu = new Core.Input { keys = Core.Keys.Menu };
                Core.vt_step(g, ref menu, 1f/72, out Core.Frame f);
                Check(f.phase == 0 && f.hud.indexCount != 0, "lobby");
                var pick = new Core.Input { choice = i };
                Core.vt_step(g, ref pick, 1f/72, out f);
                Check(f.phase == 1 && f.course + 1 == i && f.shadow != IntPtr.Zero, "exercise");
                Check(f.scene.vertexCount > 30000 && f.actors.indexCount > 3000 && f.head.point.y > 1, "geometry");
                Check(f.scene.indices != IntPtr.Zero && f.scene.vertices != IntPtr.Zero && f.guide == 1, "scene pointers");
                int[] tri = new int[f.scene.indexCount];
                Marshal.Copy(f.scene.indices, tri, 0, tri.Length);
                foreach (int index in tri) Check(index >= 0 && index < f.scene.vertexCount, "index range");
                Core.vt_suspend(g);
                var idle = new Core.Input();
                Core.vt_step(g, ref idle, 1f/72, out f);
                Check(f.phase == 2, "suspend");
            }
        }
        finally { Core.vt_destroy(g); }
        Console.WriteLine("C# -> Linux plug-in 6/6, ABI sizes " + inputBytes + " / " + frameBytes);
        return 0;
    }
}
