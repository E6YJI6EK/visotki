#!/usr/bin/env bash
# Roslyn API checks against the actual installed Unity assemblies. This does not invoke an editor build.
set -euo pipefail
cd "$(dirname "$0")/.."
editor="${UNITY_EDITOR_DIR:-$HOME/Unity/Hub/Editor/6000.7.1f1/Editor}"
data="$editor/Data"
mkdir -p BuildCache/managed
export DOTNET_CLI_HOME="$PWD/BuildCache/dotnet" DOTNET_SKIP_FIRST_TIME_EXPERIENCE=1 DOTNET_CLI_TELEMETRY_OPTOUT=1
compiler=("$data/DotNetSdk/dotnet" "$data"/DotNetSdk/sdk/*/Roslyn/bincore/csc.dll)
lib="${VISOTKI_ASSEMBLIES:-$PWD/Visotki/Library/ScriptAssemblies}"
if [[ ! -f "$lib/Unity.InputSystem.dll" ]]; then lib="$HOME/Setup Guide In-Editor Tutorial/Library/ScriptAssemblies"; fi
common=(-nologo -nostdlib -target:library -optimize+ -unsafe -langversion:9 "-r:$data/NetStandard/ref/2.1.0/netstandard.dll")
for dll in "$data"/Managed/UnityEngine/UnityEngine*.dll "$lib"/Unity.{InputSystem,Collections}.dll; do common+=("-r:$dll"); done
editorFlags=(-define:UNITY_EDITOR,UNITY_EDITOR_LINUX,ENABLE_UNITY_COLLECTIONS_CHECKS,UNITY_6000_0_OR_NEWER)
for dll in "$data"/Managed/UnityEngine/UnityEditor*.dll; do editorFlags+=("-r:$dll"); done
src=Visotki/Assets/Visotki
"${compiler[@]}" "${common[@]}" -define:UNITY_ANDROID,ENABLE_IL2CPP -out:BuildCache/managed/Android.dll "$src/Runtime/"*.cs
"${compiler[@]}" "${common[@]}" "${editorFlags[@]}" -out:BuildCache/managed/Editor.dll "$src/Runtime/"*.cs
echo "Unity runtime API checks passed (Android, Linux Editor)."
"${compiler[@]}" "${common[@]}" -target:exe -out:BuildCache/managed/BridgeChecks.exe "$src/Runtime/Core.cs" Native/tests/BridgeChecks.cs
MONO_PATH="$data/Managed/UnityEngine" LD_LIBRARY_PATH="$PWD/Visotki/Assets/Plugins/x86_64:${LD_LIBRARY_PATH:-}" \
    "$data/MonoBleedingEdge/bin/mono" BuildCache/managed/BridgeChecks.exe
