using System.Collections.Generic;
using UnityEngine;
using UnityEngine.InputSystem;
using UnityEngine.InputSystem.Controls;
using UnityEngine.XR;
using XRPad = UnityEngine.InputSystem.XR.XRController;
using XRHead = UnityEngine.InputSystem.XR.XRHMD;
using Device = UnityEngine.XR.InputDevice;
using Usages = UnityEngine.XR.CommonUsages;

namespace Visotki
{
    internal sealed class Controls
    {
        private readonly List<XRInputSubsystem> inputs = new List<XRInputSubsystem>();
        private bool haveHeight;
        private float heightBias;

        internal void PreferFloorTracking()
        {
            SubsystemManager.GetSubsystems(inputs);
            foreach (var subsystem in inputs)
                if (subsystem.running && (subsystem.GetSupportedTrackingOriginModes() & TrackingOriginModeFlags.Floor) != 0)
                    subsystem.TrySetTrackingOriginMode(TrackingOriginModeFlags.Floor);
        }

        internal static float HalfHeight(float aspect) => Mathf.Max(.685f, .964f / aspect);

        private static Core.Input Desktop(bool active, float aspect)
        {
            var input = new Core.Input();
            var mouse = Mouse.current;
            if (mouse != null)
            {
                var point = mouse.position.ReadValue();
                float scale = HalfHeight(aspect);
                input.cursorX = (2 * point.x / Mathf.Max(Screen.width, 1) - 1) * scale * aspect;
                input.cursorY = (1 - 2 * point.y / Mathf.Max(Screen.height, 1)) * scale;
                if (active && Cursor.lockState == CursorLockMode.Locked)
                {
                    Vector2 delta = mouse.delta.ReadValue() * .00234f;
                    input.lookX = delta.x;
                    input.lookY = -delta.y;
                }
                if (mouse.leftButton.isPressed || mouse.leftButton.wasPressedThisFrame) input.right.buttons |= Core.Buttons.Grab;
                if (mouse.rightButton.isPressed || mouse.rightButton.wasPressedThisFrame) input.left.buttons |= Core.Buttons.Grab;
                if (mouse.middleButton.isPressed) input.left.buttons |= Core.Buttons.Trigger;
            }
            var kb = Keyboard.current;
            if (kb == null) return input;
            input.walkX = kb.dKey.ReadValue() - kb.aKey.ReadValue();
            input.walkY = kb.wKey.ReadValue() - kb.sKey.ReadValue();
            if (kb.escapeKey.isPressed) input.keys |= Core.Keys.Pause;
            if (kb.hKey.isPressed) input.keys |= Core.Keys.Guide;
            if (kb.bKey.isPressed) input.keys |= Core.Keys.Belt;
            if (kb.qKey.isPressed) input.keys |= Core.Keys.Left;
            if (kb.rKey.isPressed) input.keys |= Core.Keys.Right;
            if (kb.f5Key.isPressed) input.keys |= Core.Keys.Restart;
            if (kb.mKey.isPressed) input.keys |= Core.Keys.Menu;
            if (kb.shiftKey.isPressed) input.keys |= Core.Keys.Walk;
            if (kb.ctrlKey.isPressed) input.keys |= Core.Keys.Crouch;
            if (kb.eKey.isPressed) input.keys |= Core.Keys.Context;
            if (kb.tabKey.isPressed) input.keys |= Core.Keys.Inventory;
            if (kb.f8Key.isPressed) input.keys |= Core.Keys.Mute;
            if (kb.cKey.isPressed) input.keys |= Core.Keys.Center;
            if (kb.fKey.isPressed) input.right.buttons |= Core.Buttons.Trigger;
            if (kb.gKey.isPressed) input.left.buttons |= Core.Buttons.Trigger;
            if (kb.spaceKey.isPressed) input.right.buttons |= Core.Buttons.Teleport;
            for (int i = 0; i < 6; ++i)
                if (kb[(Key)((int)Key.Digit1 + i)].wasPressedThisFrame) input.choice = i + 1;
            return input;
        }

        private static bool Button(Device dev, XRPad pad, InputFeatureUsage<bool> key, string name)
        {
            if (dev.TryGetFeatureValue(key, out bool on) && on) return true;
            return pad?.TryGetChildControl<ButtonControl>(name)?.isPressed == true;
        }

        private static float Analog(Device dev, XRPad pad, InputFeatureUsage<float> key, string name)
        {
            if (dev.TryGetFeatureValue(key, out float value)) return value;
            return pad?.TryGetChildControl<AxisControl>(name)?.ReadValue() ?? 0;
        }

        private static float Deadzone(float value) =>
            Mathf.Sign(value) * Mathf.Clamp01((Mathf.Abs(value) - .17f) / .83f);

        private Core.Controller Hand(bool left, ref Core.Input input)
        {
            var pad = left ? XRPad.leftHand : XRPad.rightHand;
            Device dev = InputDevices.GetDeviceAtXRNode(left ? XRNode.LeftHand : XRNode.RightHand);
            var controller = new Core.Controller();
            Vector3 position;
            Quaternion rotation;
            if (pad != null && pad.isTracked.isPressed)
            {
                position = pad.devicePosition.ReadValue();
                rotation = pad.deviceRotation.ReadValue();
            }
            else if (!dev.TryGetFeatureValue(Usages.devicePosition, out position) ||
                     !dev.TryGetFeatureValue(Usages.deviceRotation, out rotation) ||
                     (dev.TryGetFeatureValue(Usages.isTracked, out bool ok) && !ok))
                return controller;

            position.y += heightBias;
            controller.grip = new Core.Pose(position, rotation);
            controller.buttons = Core.Buttons.Tracked;
            var rayPos = pad?.TryGetChildControl<Vector3Control>("pointerPosition");
            var rayRot = pad?.TryGetChildControl<QuaternionControl>("pointerRotation");
            if (rayPos != null && rayRot != null)
                controller.pointer = new Core.Pose(rayPos.ReadValue() + heightBias * Vector3.up, rayRot.ReadValue());
            else controller.pointer = controller.grip;

            if (Analog(dev, pad, Usages.grip, "grip") > .51f || Button(dev, pad, Usages.gripButton, "gripPressed"))
                controller.buttons |= Core.Buttons.Grab;
            if (Analog(dev, pad, Usages.trigger, "trigger") > .51f || Button(dev, pad, Usages.triggerButton, "triggerPressed"))
                controller.buttons |= Core.Buttons.Trigger;
            if (Button(dev, pad, Usages.primaryButton, "primaryButton")) controller.buttons |= Core.Buttons.Teleport;
            if (Button(dev, pad, Usages.secondaryButton, "secondaryButton")) controller.buttons |= Core.Buttons.Pause;
            if (Button(dev, pad, Usages.primary2DAxisClick, "thumbstickClicked"))
                controller.buttons |= left ? Core.Buttons.Center : Core.Buttons.Help;
            if (!dev.TryGetFeatureValue(Usages.primary2DAxis, out Vector2 stick))
                stick = pad?.TryGetChildControl<Vector2Control>("thumbstick")?.ReadValue() ?? Vector2.zero;
            if (left)
            {
                input.walkX = Deadzone(stick.x);
                input.walkY = Deadzone(stick.y);
            }
            else input.turn = Deadzone(stick.x);
            return controller;
        }

        private bool ReadHead(out Vector3 position, out Quaternion rotation)
        {
            Device dev = InputDevices.GetDeviceAtXRNode(XRNode.Head);
            var hmd = InputSystem.GetDevice<XRHead>();
            position = Vector3.zero;
            rotation = Quaternion.identity;
            if (hmd != null && hmd.isTracked.isPressed)
            {
                position = hmd.centerEyePosition.ReadValue();
                rotation = hmd.centerEyeRotation.ReadValue();
            }
            else if (!dev.TryGetFeatureValue(Usages.devicePosition, out position) ||
                     !dev.TryGetFeatureValue(Usages.deviceRotation, out rotation) ||
                     (dev.TryGetFeatureValue(Usages.isTracked, out bool ok) && !ok))
                return false;
            if (!haveHeight)
            {
                heightBias = position.y < .30f ? 1.65f - position.y : 0;
                haveHeight = true;
            }
            position.y += heightBias;
            return true;
        }

        internal bool Sample(bool active, float aspect, out Core.Input input)
        {
            if (!XRSettings.isDeviceActive)
            {
                input = Desktop(active, aspect);
                return true;
            }
            input = new Core.Input { vr = 1 };
            if (!ReadHead(out Vector3 position, out Quaternion orientation)) return false;
            input.head = new Core.Pose(position, orientation);
            input.left = Hand(true, ref input);
            input.right = Hand(false, ref input);
            return true;
        }

        internal void LateHead(Transform camera, Core.Pose origin)
        {
            if (!ReadHead(out Vector3 p, out Quaternion rot)) return;
            Quaternion basis = origin.Rotation;
            camera.SetPositionAndRotation(origin.Position + basis * p, basis * rot);
        }

        internal static void Vibrate(XRNode node, float amplitude)
        {
            if (amplitude <= 0) return;
            var dev = InputDevices.GetDeviceAtXRNode(node);
            if (dev.TryGetHapticCapabilities(out var caps) && caps.supportsImpulse)
                dev.SendHapticImpulse(0, Mathf.Clamp01(amplitude), .03f);
        }
    }
}
