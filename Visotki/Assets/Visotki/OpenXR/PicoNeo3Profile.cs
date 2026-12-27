using System.Collections.Generic;
using UnityEngine.InputSystem;
using UnityEngine.InputSystem.Layouts;
using UnityEngine.InputSystem.XR;
using UnityEngine.Scripting;
using UnityEngine.XR;
using UnityEngine.XR.OpenXR.Features;
using UnityEngine.XR.OpenXR.Features.Interactions;

namespace Visotki
{
#if UNITY_EDITOR
    [UnityEditor.XR.OpenXR.Features.OpenXRFeature(
        UiName = "PICO Neo3 Controller",
        BuildTargetGroups = new[] { UnityEditor.BuildTargetGroup.Android },
        Company = "Visotki", Version = "1.0.0",
        Desc = "Grip, pointer, buttons, sticks and haptics on PICO Neo3.",
        Category = UnityEditor.XR.OpenXR.Features.FeatureCategory.Interaction,
        OpenxrExtensionStrings = "XR_BD_controller_interaction",
        FeatureId = "ru.visotki.openxr.piconeo3")]
#endif
    public sealed class PicoNeo3Profile : OpenXRInteractionFeature
    {
        private const string Profile = "/interaction_profiles/bytedance/pico_neo3_controller";
        private const string Product = "Visotki PICO Neo3 OpenXR";

        // The layout exposes Unity's familiar dual-stick controls. The paths below are the
        // actual ByteDance profile, including its binary squeeze and trigger inputs.
        [Preserve, InputControlLayout(displayName = "PICO Neo3", commonUsages = new[] { "LeftHand", "RightHand" })]
        public sealed class Neo3Pad : OculusTouchControllerProfile.OculusTouchController { }

        protected override string GetDeviceLayoutName() => nameof(Neo3Pad);

        protected override void RegisterDeviceLayout()
        {
            InputSystem.RegisterLayout<Neo3Pad>(matches: new InputDeviceMatcher()
                .WithInterface(XRUtilities.InterfaceMatchAnyVersion).WithProduct(Product));
        }

        protected override void UnregisterDeviceLayout() => InputSystem.RemoveLayout(nameof(Neo3Pad));

        private static DeviceConfig Device(string path, InputDeviceCharacteristics hand) =>
            new DeviceConfig
            {
                userPath = path,
                characteristics = InputDeviceCharacteristics.Controller | InputDeviceCharacteristics.HeldInHand |
                                  InputDeviceCharacteristics.TrackedDevice | hand
            };

        private static ActionBinding Bind(string path, string side = null) =>
            new ActionBinding
            {
                interactionProfileName = Profile, interactionPath = path,
                userPaths = side == null ? null : new List<string> { side }
            };

        private static ActionConfig Control(string name, ActionType type, string usage, string path, string other = null) =>
            new ActionConfig
            {
                name = name, localizedName = usage, type = type,
                usages = new List<string> { usage },
                bindings = other == null ? new List<ActionBinding> { Bind(path) } :
                    new List<ActionBinding> { Bind(path, UserPaths.leftHand), Bind(other, UserPaths.rightHand) }
            };

        protected override void RegisterActionMapsWithRuntime()
        {
            var map = new ActionMapConfig
            {
                name = "visotkineo3", localizedName = Product, manufacturer = "PICO", serialNumber = "",
                desiredInteractionProfile = Profile,
                deviceInfos = new List<DeviceConfig>
                {
                    Device(UserPaths.leftHand, InputDeviceCharacteristics.Left),
                    Device(UserPaths.rightHand, InputDeviceCharacteristics.Right)
                },
                actions = new List<ActionConfig>
                {
                    Control("thumbstick", ActionType.Axis2D, "Primary2DAxis", "/input/thumbstick"),
                    Control("grip", ActionType.Axis1D, "Grip", "/input/squeeze/value"),
                    Control("gripPressed", ActionType.Binary, "GripButton", "/input/squeeze/click"),
                    Control("menu", ActionType.Binary, "MenuButton", "/input/menu/click"),
                    Control("primaryButton", ActionType.Binary, "PrimaryButton", "/input/x/click", "/input/a/click"),
                    Control("primaryTouched", ActionType.Binary, "PrimaryTouch", "/input/x/touch", "/input/a/touch"),
                    Control("secondaryButton", ActionType.Binary, "SecondaryButton", "/input/y/click", "/input/b/click"),
                    Control("secondaryTouched", ActionType.Binary, "SecondaryTouch", "/input/y/touch", "/input/b/touch"),
                    Control("trigger", ActionType.Axis1D, "Trigger", "/input/trigger/value"),
                    Control("triggerPressed", ActionType.Binary, "TriggerButton", "/input/trigger/click"),
                    Control("triggerTouched", ActionType.Binary, "TriggerTouch", "/input/trigger/touch"),
                    Control("thumbstickClicked", ActionType.Binary, "Primary2DAxisClick", "/input/thumbstick/click"),
                    Control("thumbstickTouched", ActionType.Binary, "Primary2DAxisTouch", "/input/thumbstick/touch"),
                    Control("devicePose", ActionType.Pose, "Device", "/input/grip/pose"),
                    Control("pointer", ActionType.Pose, "Pointer", "/input/aim/pose"),
                    Control("haptic", ActionType.Vibrate, "Haptic", "/output/haptic")
                }
            };
            AddActionMap(map);
        }
    }
}
