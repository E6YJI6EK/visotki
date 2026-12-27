using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using UnityEngine;
using UnityEngine.XR;

namespace Visotki
{
    [DisallowMultipleComponent]
    public sealed class Trainer : MonoBehaviour
    {
        public enum Exercise { Menu, Rescue, Fire, Antenna, Rope, Ladder, Scaffolding }

        [Tooltip("Можно сразу открыть выбранное упражнение для проверки в редакторе.")]
        public Exercise startWith;
        [Tooltip("Доля рекомендованного разрешения на глаз.")]
        [Range(.65f, 1.25f)] public float eyeResolution = .90f;

        private readonly Controls controls = new Controls();
        private readonly List<AudioClip> clips = new List<AudioClip>();
        private Camera view;
        private IntPtr instance;
        private Core.Frame frame;
        private AudioSource sound, prompts;
        private DisplayMesh scene, actors, transparent, hud;
        private Texture2D letters, materials, shadow;
        private int revision = -1, lastReport, lastGuide, lastSound;
        private bool xr, fresh = true;

        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
        static void StartInEmptyScene()
        {
            if (!FindAnyObjectByType<Trainer>())
                new GameObject("Высота • учебный полигон").AddComponent<Trainer>();
        }

        private static Texture2D Texture(string id, int width, int height, TextureFormat format)
        {
            TextAsset data = Resources.Load<TextAsset>("Height/" + id);
            if (!data) throw new InvalidOperationException("Не найден ресурс " + id);
            var map = new Texture2D(width, height, format, true, true)
            {
                name = id,
                wrapMode = id == "letters" ? TextureWrapMode.Clamp : TextureWrapMode.Repeat,
                filterMode = FilterMode.Trilinear
            };
            map.LoadRawTextureData(data.bytes);
            map.Apply(true, true);
            return map;
        }

        private void Awake()
        {
            if (Core.vt_check(3, Marshal.SizeOf<Core.Input>(), Marshal.SizeOf<Core.Frame>()) != 1)
                throw new InvalidOperationException("Обновите libvisotki_core командой tools/build-plugins.sh");
            instance = Core.vt_create();
            int[] scores = new int[6];
            for (int i = 0; i < scores.Length; ++i) scores[i] = PlayerPrefs.GetInt("best" + i);
            lastGuide = PlayerPrefs.GetInt("guide", 1);
            lastSound = PlayerPrefs.GetInt("sound", 1);
            Core.vt_profile(instance, scores, lastGuide, lastSound);

            view = Camera.main;
            if (!view)
            {
                view = new GameObject("Обзор", typeof(Camera), typeof(AudioListener)).GetComponent<Camera>();
                view.tag = "MainCamera";
            }
            if (!view.GetComponent<AudioListener>()) view.gameObject.AddComponent<AudioListener>();
            view.nearClipPlane = .035f;
            view.farClipPlane = 150;
            view.clearFlags = CameraClearFlags.SolidColor;
            view.backgroundColor = new Color(.40f, .69f, .93f, 1);
            view.allowHDR = false;
            var shader = Resources.Load<Shader>("Height/Surface");
            if (!shader) throw new InvalidOperationException("Не найден шейдер полигона");
            letters = Texture("letters", 1536, 1024, TextureFormat.R8);
            materials = Texture("materials", 512, 512, TextureFormat.RGBA32);
            shadow = new Texture2D(2048, 2048, TextureFormat.R16, false, true)
            {
                name = "Карта высот", filterMode = FilterMode.Point, wrapMode = TextureWrapMode.Clamp
            };
            scene = new DisplayMesh(transform, "Полигон", shader, 2000, letters, materials, shadow, false, false, false);
            actors = new DisplayMesh(transform, "Снаряжение и руки", shader, 2010, letters, materials, shadow, true, false, false);
            transparent = new DisplayMesh(transform, "Зоны захвата", shader, 3000, letters, materials, shadow, true, true, false);
            hud = new DisplayMesh(transform, "Задание и баллы", shader, 4000, letters, materials, shadow, true, true, true);

            prompts = gameObject.AddComponent<AudioSource>();
            sound = gameObject.AddComponent<AudioSource>();
            prompts.playOnAwake = sound.playOnAwake = false;
            for (int i = 0; ; ++i)
            {
                var file = Core.vt_audio(i);
                if (file == IntPtr.Zero) break;
                string path = Marshal.PtrToStringAnsi(file);
                clips.Add(Resources.Load<AudioClip>("Height/" + path.Substring(0, path.Length - 4)));
            }
            if (XRSettings.isDeviceActive) XRSettings.eyeTextureResolutionScale = eyeResolution;
            controls.PreferFloorTracking();
            Application.onBeforeRender += BeforeRender;
        }

        private void BeforeRender()
        {
            if (xr && view && frame.revision > 0) controls.LateHead(view.transform, frame.origin);
        }

        private unsafe void AudioFrame()
        {
            if (frame.sound == 0) { prompts.Stop(); sound.Stop(); return; }
            Core.Cue* cues = (Core.Cue*)frame.sounds.ToPointer();
            for (int i = 0; i < frame.count; ++i)
            {
                var cue = cues[i];
                var clip = clips[cue.id];
                if (!clip) continue;
                if (cue.id < 11)
                {
                    prompts.clip = clip;
                    prompts.volume = cue.gain;
                    prompts.Play();
                }
                else sound.PlayOneShot(clip, cue.gain);
            }
        }

        private void Save()
        {
            if (lastGuide == frame.guide && lastSound == frame.sound && lastReport == frame.report) return;
            PlayerPrefs.SetInt("guide", lastGuide = frame.guide);
            PlayerPrefs.SetInt("sound", lastSound = frame.sound);
            if (lastReport != frame.report)
            {
                lastReport = frame.report;
                PlayerPrefs.SetInt("best" + frame.course, Core.vt_best(instance, frame.course));
                IntPtr bytes = Core.vt_report(instance, out int size);
                byte[] data = new byte[size];
                Marshal.Copy(bytes, data, 0, size);
                try
                {
                    string dir = Path.Combine(Application.persistentDataPath, "attempts");
                    Directory.CreateDirectory(dir);
                    string file = DateTime.Now.ToString("yyyy-MM-dd_HH-mm-ss-fff") + "_" + (frame.course + 1) + ".csv";
                    File.WriteAllText(Path.Combine(dir, file), Encoding.UTF8.GetString(data), new UTF8Encoding(true));
                }
                catch (Exception e) { Debug.LogWarning("Не удалось сохранить отчёт. " + e.Message); }
            }
            PlayerPrefs.Save();
        }

        private void Update()
        {
            if (instance == IntPtr.Zero) return;
            if (!controls.Sample(frame.phase == 1, view.aspect, out var input))
            {
                Core.vt_suspend(instance);
                return;
            }
            xr = input.vr != 0;
            if (fresh && startWith != Exercise.Menu) input.choice = (int)startWith;
            fresh = false;
            Core.vt_step(instance, ref input, Time.unscaledDeltaTime, out frame);
            if (!xr)
            {
                view.fieldOfView = 2 * Mathf.Atan(Controls.HalfHeight(view.aspect)) * Mathf.Rad2Deg;
                bool capture = frame.phase == 1 && Application.isFocused;
                Cursor.lockState = capture ? CursorLockMode.Locked : CursorLockMode.None;
                Cursor.visible = !capture;
            }
            else
            {
                Controls.Vibrate(XRNode.LeftHand, frame.leftHaptic);
                Controls.Vibrate(XRNode.RightHand, frame.rightHaptic);
            }
            view.transform.SetPositionAndRotation(frame.head.Position, frame.head.Rotation);
            if (revision != frame.revision)
            {
                prompts.Stop();
                sound.Stop();
                revision = frame.revision;
                shadow.LoadRawTextureData(frame.shadow, 2048 * 2048 * 2);
                shadow.Apply(false, false);
                scene.Upload(frame.scene);
            }
            actors.Upload(frame.actors);
            transparent.Upload(frame.transparent);
            hud.Upload(frame.hud);
            AudioFrame();
            Save();
            if (frame.quit != 0)
            {
#if UNITY_EDITOR
                UnityEditor.EditorApplication.isPlaying = false;
#else
                Application.Quit();
#endif
            }
        }

        private void OnApplicationFocus(bool focus)
        {
            if (!focus && instance != IntPtr.Zero) Core.vt_suspend(instance);
        }

        private void OnApplicationPause(bool paused)
        {
            if (paused && instance != IntPtr.Zero) Core.vt_suspend(instance);
        }

        private void OnDestroy()
        {
            Application.onBeforeRender -= BeforeRender;
            Cursor.lockState = CursorLockMode.None;
            Cursor.visible = true;
            if (instance != IntPtr.Zero) Core.vt_destroy(instance);
            instance = IntPtr.Zero;
            scene?.Dispose();
            actors?.Dispose();
            transparent?.Dispose();
            hud?.Dispose();
            Destroy(letters);
            Destroy(materials);
            Destroy(shadow);
        }
    }
}
