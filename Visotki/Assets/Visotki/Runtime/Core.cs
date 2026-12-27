using System;
using System.Runtime.InteropServices;
using UnityEngine;

namespace Visotki
{
    // Native poses are expressed in metres, with -Z forward. This is the only axis conversion.
    internal static class Core
    {
        private const string Library = "visotki_core";

        [StructLayout(LayoutKind.Sequential)]
        public struct Pose
        {
            public Vector3 point, right, up, back;
            public static Vector3 Flip(Vector3 a) => new Vector3(a.x, a.y, -a.z);
            public Vector3 Position => Flip(point);
            public Quaternion Rotation => Quaternion.LookRotation(Flip(-back), Flip(up));

            public Pose(Vector3 position, Quaternion rotation)
            {
                point = Flip(position);
                right = Flip(rotation * Vector3.right);
                up = Flip(rotation * Vector3.up);
                back = Flip(rotation * Vector3.back);
            }
        }

        [Flags]
        internal enum Buttons : uint
        {
            Grab = 1, Trigger = 2, Teleport = 4, Pause = 8, Help = 16, Center = 32, Tracked = 64
        }

        [Flags]
        internal enum Keys : uint
        {
            Pause = 1, Guide = 2, Belt = 4, Left = 8, Right = 16, Restart = 32, Menu = 64,
            Walk = 128, Crouch = 256, Context = 512, Mute = 1024, Center = 2048, Inventory = 4096
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct Controller
        {
            public Pose grip, pointer;
            public Buttons buttons;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct Input
        {
            public Pose head;
            public Controller left, right;
            public float walkX, walkY, turn, lookX, lookY, cursorX, cursorY;
            public Keys keys;
            public int choice, vr;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct Batch
        {
            public IntPtr vertices, indices;
            public int vertexCount, indexCount;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct Cue
        {
            public int id;
            public float gain;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct Frame
        {
            public Batch scene, actors, transparent, hud;
            public IntPtr shadow, sounds;
            public Pose head, origin;
            public float leftHaptic, rightHaptic;
            public int count, revision, phase, report, quit, guide, sound, course;
        }

        [DllImport(Library)] internal static extern int vt_check(int version, int inputSize, int frameSize);
        [DllImport(Library)] internal static extern IntPtr vt_create();
        [DllImport(Library)] internal static extern void vt_destroy(IntPtr game);
        [DllImport(Library)] internal static extern void vt_step(IntPtr game, ref Input input, float dt, out Frame frame);
        [DllImport(Library)] internal static extern void vt_suspend(IntPtr game);
        [DllImport(Library)] internal static extern void vt_profile(IntPtr game, [In] int[] scores, int guide, int sound);
        [DllImport(Library)] internal static extern int vt_best(IntPtr game, int index);
        [DllImport(Library)] internal static extern IntPtr vt_audio(int index);
        [DllImport(Library)] internal static extern IntPtr vt_report(IntPtr game, out int bytes);
    }
}
