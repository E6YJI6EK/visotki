#!/usr/bin/env python3
"""Compile the editor menu and Neo3 profile against installed Unity XR sources, without a Unity session."""
from pathlib import Path
import json
import os
import subprocess as sp
import sys
import tarfile

root = Path(__file__).resolve().parents[1]
os.chdir(root)
editor = Path(os.environ.get("UNITY_EDITOR_DIR", Path.home() / "Unity/Hub/Editor/6000.7.1f1/Editor"))
data = editor / "Data"
packages = data / "Resources/PackageManager"
builtin = packages/"BuiltInPackages"
android = data/"PlaybackEngines/AndroidPlayer"
project = root/"Visotki/Assets/Visotki"
cache = root/"BuildCache/managed/xr"
cache.mkdir(parents=True,exist_ok=True)
os.environ["DOTNET_CLI_HOME"] = str(root/"BuildCache/dotnet")
os.environ["DOTNET_CLI_TELEMETRY_OPTOUT"] = "1"
archive = packages/"Editor/com.unity.xr.openxr-1.19.0.tgz"
xr = cache/"package"
if not (xr/"package.json").is_file() or archive.stat().st_mtime>(xr/"package.json").stat().st_mtime:
    with tarfile.open(archive, "r:gz") as pkg:
        pkg.extractall(cache, [m for m in pkg.getmembers() if m.isfile() and m.name.endswith((".cs",".json",".asmdef"))], filter="data")
    (xr/"package.json").touch()
sdk = data/"DotNetSdk"
invoke = [str(sdk/"dotnet"), str(next(sdk.glob("sdk/*/Roslyn/bincore/csc.dll")))]
lib = Path(os.environ.get("VISOTKI_ASSEMBLIES", root/"Visotki/Library/ScriptAssemblies"))
if not (lib/"Unity.InputSystem.dll").is_file():
    lib = Path.home()/"Setup Guide In-Editor Tutorial/Library/ScriptAssemblies"
base = [data/"Managed/UnityEngine/Unity.Scripting.dll",data/"NetStandard/ref/2.1.0/netstandard.dll",lib/"Unity.InputSystem.dll",lib/"Unity.Collections.dll"]
base += list((data/"Managed/UnityEngine").glob("UnityEngine*.dll"))
managed = base + list((data/"Managed/UnityEngine").glob("UnityEditor*.dll"))
managed += [android/"UnityEditor.Android.Extensions.dll", android/"Unity.Android.Gradle.dll",android/"Unity.Android.Types.dll"]
defines = ["UNITY_6000_0_OR_NEWER","UNITY_2021_3_OR_NEWER","UNITY_2022_1_OR_NEWER","UNITY_2022_2_OR_NEWER",
           "UNITY_2022_3_OR_NEWER","ENABLE_INPUT_SYSTEM","ENABLE_VR","ENABLE_XR_MODULE","NET_STANDARD_2_1",
           "UNITY_ANDROID","ENABLE_UNITY_COLLECTIONS_CHECKS","UNITY_INCLUDE_MODULES"]
defines += [f"UNITY_6000_{v}_OR_NEWER" for v in range(1,8)]
editorSymbols = defines + ["UNITY_EDITOR","UNITY_EDITOR_LINUX"]
flags = ["-nologo", "-nostdlib", "-target:library", "-optimize+", "-unsafe","-langversion:9"]

def sources(directory):
    directories = {f.parent for f in directory.rglob("*.asmdef") if f.parent!=directory}
    return [s for s in directory.rglob("*.cs") if not directories.intersection(s.parents)]

def build(name, directory, refs, symbols, extra=(), check=False):
    output = cache/(name+".dll")
    files = sources(directory)
    assert files, directory
    if not check and output.is_file() and all(f.stat().st_mtime < output.stat().st_mtime for f in files+refs+[Path(__file__)]):
        refs.append(output)
        return
    opts = flags + ["-define:"+",".join(symbols+list(extra)), "-out:"+str(output)]
    if not check: opts+=["-warn:0"]
    command = invoke + opts + ["-r:"+str(f) for f in refs] + [str(f) for f in files]
    print("Compiling",name, flush=True)
    if sp.run(command).returncode: sys.exit(1)
    refs.append(output)

def libraries(refs, symbols):
    core=builtin/"com.unity.xr.core-utils"
    xrman=builtin/"com.unity.xr.management"
    build("UnityEngine.SpatialTracking",builtin/"com.unity.xr.legacyinputhelpers/Runtime/TrackedPoseDriver",refs,symbols)
    build("Unity.XR.CoreUtils",core/"Runtime",refs,symbols,["INCLUDE_INPUT_SYSTEM","INCLUDE_PHYSICS_MODULE",
              "INCLUDE_LEGACY_INPUT_HELPERS","HAS_SET_LOCAL_POSITION_AND_ROTATION","HAS_GET_POSITION_AND_ROTATION"])
    build("Unity.XR.Management",xrman/"Runtime",refs,symbols)
    build("Unity.XR.CoreUtils.Editor",core/"Editor",refs,symbols)
    build("Unity.XR.Management.Editor",xrman/"Editor",refs,symbols)
    build("Unity.XR.OpenXR",xr/"Runtime",refs,symbols,["INPUT_SYSTEM_POSE_VALID","INPUT_SYSTEM_BINDING_VALIDATOR",
          "SPACEWARP_RIGHT_HAND_NDC_SUPPORTED","LIFECYCLE_APIS_AVAILABLE","UNITY_ENGINE_MIPMAPS_SUPPORT"])
    build("Unity.XR.OpenXR.Features.MetaQuestSupport",xr/"Runtime/MetaQuest",refs,symbols)
    build("Visotki.OpenXR",project/"OpenXR",refs,symbols,check=True)
    build("Unity.XR.OpenXR.Editor",xr/"Editor",refs,symbols,["LIFECYCLE_APIS_AVAILABLE","XR_MGMT_3_2_0_OR_NEWER","XR_MGMT_4_4_0_OR_NEWER","XRM_4_7_0_OR_NEWER"])
    build("Visotki.Editor",project/"Editor",refs,symbols,check=True)

libraries(managed,editorSymbols)
print("OpenXR profile and Unity Editor API checks passed.")

