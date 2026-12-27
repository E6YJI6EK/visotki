using System;
using System.IO;
using System.Linq;
using UnityEditor;
using UnityEditor.Build;
using UnityEditor.Build.Reporting;
using UnityEditor.SceneManagement;
using UnityEditor.XR.Management;
using UnityEditor.XR.Management.Metadata;
using UnityEditor.XR.OpenXR.Features;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.XR.Management;
using UnityEngine.XR.OpenXR;
using UnityEngine.XR.OpenXR.Features.Interactions;
using UnityEngine.XR.OpenXR.Features.MetaQuestSupport;

namespace Visotki.Editor
{
    public static class TrainerBuild
    {
        private const string Scene = "Assets/Visotki/Scenes/Training.unity";
        private const string XrAsset = "Assets/XR/XRGeneralSettingsPerBuildTarget.asset";

        [MenuItem("Высота/Открыть полигон")]
        public static void Open()
        {
            if (EditorSceneManager.SaveCurrentModifiedScenesIfUserWantsTo())
                EditorSceneManager.OpenScene(Scene);
        }

        [MenuItem("Высота/Проверить проект")]
        public static void Check()
        {
            var training = AssetDatabase.LoadAssetAtPath<SceneAsset>(Scene);
            var shader = Resources.Load<Shader>("Height/Surface");
            if (training == null || !shader || ShaderUtil.ShaderHasError(shader))
                throw new BuildFailedException("Проверьте сцену Training и шейдер Surface.");
            if (!Resources.Load<TextAsset>("Height/letters") || !Resources.Load<TextAsset>("Height/materials"))
                throw new BuildFailedException("Не найдены ресурсы полигона.");
            var names = new[] { "x86_64", "Android/arm64-v8a" };
            foreach (string platform in names)
            {
                string path = "Assets/Plugins/" + platform + "/libvisotki_core.so";
                if (!(AssetImporter.GetAtPath(path) is PluginImporter importer) ||
                    !importer.GetCompatibleWithPlatform(platform == names[0] ?
                        BuildTarget.StandaloneLinux64 : BuildTarget.Android))
                    throw new BuildFailedException("Проверьте библиотеку " + path);
            }
            Debug.Log("Высота. Ресурсы, сцена и плагины найдены.");
        }

        [MenuItem("Высота/Настроить Android OpenXR")]
        public static void ConfigureHeadset()
        {
            const BuildTargetGroup group = BuildTargetGroup.Android;
            var target = NamedBuildTarget.Android;
            PlayerSettings.colorSpace = ColorSpace.Linear;
            PlayerSettings.SetApplicationIdentifier(target, "ru.visotki.trainer.unity");
            PlayerSettings.SetScriptingBackend(target, ScriptingImplementation.IL2CPP);
            PlayerSettings.Android.targetArchitectures = AndroidArchitecture.ARM64;
            PlayerSettings.Android.minSdkVersion = AndroidSdkVersions.AndroidApiLevel29;
            PlayerSettings.Android.targetSdkVersion = AndroidSdkVersions.AndroidApiLevel35;
            PlayerSettings.Android.applicationEntry = AndroidApplicationEntry.GameActivity;
            PlayerSettings.SetUseDefaultGraphicsAPIs(BuildTarget.Android, false);
            PlayerSettings.SetGraphicsAPIs(BuildTarget.Android, new[] { GraphicsDeviceType.Vulkan });
            if (!EditorBuildSettings.TryGetConfigObject(XRGeneralSettings.settingsKey,
                out XRGeneralSettingsPerBuildTarget targets) || !targets)
            {
                if (!AssetDatabase.IsValidFolder("Assets/XR"))
                    AssetDatabase.CreateFolder("Assets", "XR");
                targets = AssetDatabase.LoadAssetAtPath<XRGeneralSettingsPerBuildTarget>(XrAsset);
                if (!targets)
                {
                    targets = ScriptableObject.CreateInstance<XRGeneralSettingsPerBuildTarget>();
                    AssetDatabase.CreateAsset(targets, XrAsset);
                }
                EditorBuildSettings.AddConfigObject(XRGeneralSettings.settingsKey, targets, true);
            }
            if (!targets.HasManagerSettingsForBuildTarget(group))
                targets.CreateDefaultManagerSettingsForBuildTarget(group);
            var general = targets.SettingsForBuildTarget(group);
            general.InitManagerOnStart = true;
            var settings = general.Manager;
            if (!settings.activeLoaders.Any(l => l is OpenXRLoader) &&
                !XRPackageMetadataStore.AssignLoader(settings, typeof(OpenXRLoader).FullName, group))
                throw new BuildFailedException("Не удалось подключить OpenXR Loader.");
            EditorUtility.SetDirty(settings);
            EditorUtility.SetDirty(general);
            EditorUtility.SetDirty(targets);
            FeatureHelpers.RefreshFeatures(group);
            var xr = OpenXRSettings.GetSettingsForBuildTargetGroup(group);
            if (!xr) throw new BuildFailedException("Отсутствуют настройки Android OpenXR.");
            xr.renderMode = OpenXRSettings.RenderMode.SinglePassInstanced;
            Type[] profiles =
            {
                typeof(MetaQuestFeature), typeof(OculusTouchControllerProfile),
                typeof(MetaQuestTouchPlusControllerProfile), typeof(PicoNeo3Profile)
            };
            var features = xr.GetFeatures();
            foreach (Type type in profiles)
            {
                var feature = features.FirstOrDefault(x => x && x.GetType() == type);
                if (!feature) throw new BuildFailedException("Нет профиля OpenXR " + type.Name);
                feature.enabled = true;
                EditorUtility.SetDirty(feature);
            }
            EditorUtility.SetDirty(xr);
            AssetDatabase.SaveAssets();
            Debug.Log("Android OpenXR. Включены PICO Neo3, Oculus Touch и Touch Plus.");
        }

        [MenuItem("Высота/Собрать Linux для экрана")]
        public static void Linux() => Build(BuildTarget.StandaloneLinux64, "Linux/Visotki");

        [MenuItem("Высота/Собрать APK для VR")]
        public static void Android()
        {
            ConfigureHeadset();
            EditorUserBuildSettings.buildAppBundle = false;
            Build(BuildTarget.Android, "Android/Visotki-Unity.apk");
        }

        private static void Build(BuildTarget target, string output)
        {
            Check();
            string path = Path.GetFullPath(Path.Combine(Application.dataPath, "../../Builds/Unity", output));
            Directory.CreateDirectory(Path.GetDirectoryName(path));
            var report = BuildPipeline.BuildPlayer(new BuildPlayerOptions
            {
                scenes = new[] { Scene }, target = target,
                locationPathName = path, options = BuildOptions.None
            });
            if (report.summary.result != BuildResult.Succeeded)
                throw new BuildFailedException("Сборка остановлена. " + report.summary.result);
            Debug.Log("Готово. " + path);
        }
    }
}
