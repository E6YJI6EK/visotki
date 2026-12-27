using System;
using System.Runtime.InteropServices;
using Unity.Collections;
using Unity.Collections.LowLevel.Unsafe;
using UnityEngine;
using UnityEngine.Rendering;
using Object = UnityEngine.Object;

namespace Visotki
{
    // Mesh data is contiguous. A native frame stays alive until vt_step runs again.
    internal sealed class DisplayMesh : IDisposable
    {
        [StructLayout(LayoutKind.Sequential)]
        private struct Vertex
        {
            public Vector3 p, n;
            public Color32 rgba;
            public Vector3 surface;
        }

        private static readonly VertexAttributeDescriptor[] Layout =
        {
            new VertexAttributeDescriptor(VertexAttribute.Position, VertexAttributeFormat.Float32, 3),
            new VertexAttributeDescriptor(VertexAttribute.Normal, VertexAttributeFormat.Float32, 3),
            new VertexAttributeDescriptor(VertexAttribute.Color, VertexAttributeFormat.UNorm8, 4),
            new VertexAttributeDescriptor(VertexAttribute.TexCoord0, VertexAttributeFormat.Float32, 3)
        };
        private const MeshUpdateFlags Flags = MeshUpdateFlags.DontRecalculateBounds |
                                              MeshUpdateFlags.DontValidateIndices |
                                              MeshUpdateFlags.DontResetBoneBounds;
        private static readonly Bounds EntireYard = new Bounds(Vector3.zero, Vector3.one * 260);
        private readonly Mesh mesh;
        private readonly MeshRenderer renderer;
        private int maxV, maxI;

        internal DisplayMesh(Transform parent, string name, Shader shader, int queue,
            Texture2D letters, Texture2D materials, Texture2D shadow, bool dynamic, bool blend, bool overlay)
        {
            var model = new GameObject(name, typeof(MeshFilter), typeof(MeshRenderer));
            model.transform.SetParent(parent, false);
            mesh = new Mesh { name = name };
            if (dynamic) mesh.MarkDynamic();
            model.GetComponent<MeshFilter>().sharedMesh = mesh;
            renderer = model.GetComponent<MeshRenderer>();
            renderer.shadowCastingMode = ShadowCastingMode.Off;
            renderer.receiveShadows = false;
            var material = new Material(shader) { name = name, renderQueue = queue, enableInstancing = true };
            material.SetTexture("_Letters", letters);
            material.SetTexture("_Materials", materials);
            material.SetTexture("_Shadow", shadow);
            material.SetInt("_ZWrite", blend ? 0 : 1);
            material.SetInt("_ZTest", (int)(overlay ? CompareFunction.Always : CompareFunction.LessEqual));
            material.SetInt("_SrcBlend", (int)(blend ? BlendMode.SrcAlpha : BlendMode.One));
            material.SetInt("_DstBlend", (int)(blend ? BlendMode.OneMinusSrcAlpha : BlendMode.Zero));
            renderer.sharedMaterial = material;
        }

        private static unsafe NativeArray<T> Borrow<T>(IntPtr p, int length) where T : struct
        {
            var view = NativeArrayUnsafeUtility.ConvertExistingDataToNativeArray<T>(
                p.ToPointer(), length, Allocator.None);
#if ENABLE_UNITY_COLLECTIONS_CHECKS
            NativeArrayUnsafeUtility.SetAtomicSafetyHandle(ref view, AtomicSafetyHandle.GetTempMemoryHandle());
#endif
            return view;
        }

        internal void Upload(Core.Batch data)
        {
            renderer.enabled = data.indexCount > 0;
            if (!renderer.enabled) return;
            if (data.vertexCount > maxV)
            {
                maxV = Mathf.NextPowerOfTwo(data.vertexCount);
                mesh.SetVertexBufferParams(maxV, Layout);
            }
            if (data.indexCount > maxI)
            {
                maxI = Mathf.NextPowerOfTwo(data.indexCount);
                mesh.SetIndexBufferParams(maxI, IndexFormat.UInt32);
            }

            mesh.SetVertexBufferData(Borrow<Vertex>(data.vertices, data.vertexCount), 0, 0, data.vertexCount, 0, Flags);
            mesh.SetIndexBufferData(Borrow<uint>(data.indices, data.indexCount), 0, 0, data.indexCount, Flags);
            mesh.subMeshCount = 1;
            var draw = new SubMeshDescriptor(0, data.indexCount, MeshTopology.Triangles)
            {
                bounds = EntireYard, vertexCount = data.vertexCount
            };
            mesh.SetSubMesh(0, draw, Flags);
            mesh.bounds = EntireYard;
        }

        public void Dispose()
        {
            if (renderer) Object.Destroy(renderer.sharedMaterial);
            Object.Destroy(mesh);
        }
    }
}
