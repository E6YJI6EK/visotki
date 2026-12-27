#!/usr/bin/env python3
"""Assign stable asset IDs when bootstrapping from source without Library/."""
from pathlib import Path
import uuid

root = Path(__file__).resolve().parents[1] / "Visotki/Assets"
known = {"Trainer.cs": "3fc2d8089d9c4dfbb0481fb8d1334597",
         "Training.unity": "fd612f464f51416e939edd57d470d2e7"}


def plugin(android):
    mob = int(android)
    pc = 1 - mob
    return f"""PluginImporter:
  externalObjects: {{}}
  serializedVersion: 2
  iconMap: {{}}
  executionOrder: {{}}
  defineConstraints: []
  isPreloaded: 0
  isOverridable: 0
  isExplicitlyReferenced: 0
  validateReferences: 1
  platformData:
  - first:
      '': Any
    second:
      enabled: 0
      settings:
        Exclude Android: {pc}
        Exclude Editor: {mob}
        Exclude Linux64: {mob}
        Exclude OSXUniversal: 1
        Exclude Win: 1
        Exclude Win64: 1
  - first:
      Android: Android
    second:
      enabled: {mob}
      settings:
        CPU: ARM64
  - first:
      Any: 
    second:
      enabled: 0
      settings: {{}}
  - first:
      Editor: Editor
    second:
      enabled: {pc}
      settings:
        CPU: x86_64
        OS: Linux
        DefaultValueInitialized: true
  - first:
      Standalone: Linux64
    second:
      enabled: {pc}
      settings:
        CPU: x86_64
  userData: 
  assetBundleName: 
  assetBundleVariant: 
"""


def importer(p):
    if p.suffix == ".so":
        return plugin("Android" in p.parts)
    kind = {".cs": "MonoImporter", ".asmdef": "AssemblyDefinitionImporter",
            ".shader": "ShaderImporter", ".wav": "AudioImporter",
            ".bytes": "TextScriptImporter", ".txt": "TextScriptImporter"}.get(p.suffix, "DefaultImporter")
    body = "folderAsset: yes\n" if p.is_dir() else ""
    body += kind + ":\n  externalObjects: {}\n"
    if p.suffix == ".cs":
        body += "  serializedVersion: 2\n  defaultReferences: []\n  executionOrder: 0\n  icon: {instanceID: 0}\n"
    elif p.suffix == ".shader":
        body += "  defaultTextures: []\n  nonModifiableTextures: []\n"
    elif p.suffix == ".wav":
        body += """  serializedVersion: 8
  defaultSettings:
    serializedVersion: 2
    loadType: 0
    sampleRateSetting: 0
    sampleRateOverride: 24000
    compressionFormat: 1
    quality: 0.85
    conversionMode: 0
    preloadAudioData: 1
  platformSettingOverrides: {}
  forceToMono: 1
  normalize: 0
  loadInBackground: 0
  ambisonic: 0
  3D: 0
"""
    return body + "  userData: \n  assetBundleName: \n  assetBundleVariant: \n"


for p in sorted(root.rglob("*")):
    meta = Path(str(p) + ".meta")
    if p.name.startswith(".") or p.suffix == ".meta" or meta.exists():
        continue
    guid = known.get(p.name, uuid.uuid5(uuid.NAMESPACE_URL, "ru.visotki/" + str(p.relative_to(root))).hex)
    meta.write_text(f"fileFormatVersion: 2\nguid: {guid}\n" + importer(p))

