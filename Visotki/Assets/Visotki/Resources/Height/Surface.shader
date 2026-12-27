Shader "Visotki/Surface"
{
    Properties
    {
        _Letters ("Glyphs", 2D) = "white" {}
        _Materials ("Materials", 2D) = "gray" {}
        _Shadow ("Sun depth", 2D) = "black" {}
        [HideInInspector] _ZWrite ("Depth write", Float) = 1
        [HideInInspector] _ZTest ("Depth test", Float) = 4
        [HideInInspector] _SrcBlend ("Source", Float) = 1
        [HideInInspector] _DstBlend ("Destination", Float) = 0
    }
    SubShader
    {
        Tags { "Queue" = "Geometry" "RenderType" = "Opaque" "DisableBatching" = "True" }
        Pass
        {
            Cull Off
            ZWrite [_ZWrite]
            ZTest [_ZTest]
            Blend [_SrcBlend] [_DstBlend]
            CGPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #pragma target 3.5
            #pragma multi_compile_instancing
            #include "UnityCG.cginc"

            sampler2D _Letters, _Materials, _Shadow;
            struct InputVertex
            {
                float3 point : POSITION;
                float3 normal : NORMAL;
                float4 tint : COLOR;
                float3 surface : TEXCOORD0;
                UNITY_VERTEX_INPUT_INSTANCE_ID
            };
            struct OutputVertex
            {
                float4 position : SV_POSITION;
                float3 normal : TEXCOORD0;
                float3 point : TEXCOORD1;
                float4 tint : COLOR;
                float3 surface : TEXCOORD2;
                UNITY_VERTEX_OUTPUT_STEREO
            };

            OutputVertex vert(InputVertex v)
            {
                OutputVertex o;
                UNITY_SETUP_INSTANCE_ID(v);
                UNITY_INITIALIZE_OUTPUT(OutputVertex,o);
                UNITY_INITIALIZE_VERTEX_OUTPUT_STEREO(o);
                o.position = mul(UNITY_MATRIX_VP, float4(v.point * float3(1,1,-1), 1));
                o.point = v.point;
                o.normal = v.normal;
                o.tint = v.tint;
                o.surface = v.surface;
                return o;
            }

            static const float3 Sun = float3(.46227,.82548,.32194);
            float SampleShadow(float2 p, float y)
            {
                return step(tex2Dlod(_Shadow,float4(p,0,0)).r,y);
            }
            float Sunlight(float3 p)
            {
                float2 uv = ((p.xz - float2(.56,.39)*p.y - float2(6,-7))/52 + .5)*2048 - .5;
                float y = (p.y+.048)*.03125;
                float2 d = frac(uv), baseUV = (clamp(floor(uv),0,2046)+.5)/2048;
                float2 du = float2(1./2048,0), dv = du.yx;
                return lerp(lerp(SampleShadow(baseUV,y),SampleShadow(baseUV+du,y),d.x),
                            lerp(SampleShadow(baseUV+dv,y),SampleShadow(baseUV+du+dv,y),d.x),d.y);
            }
            float3 Sky(float3 ray)
            {
                float3 sky = lerp(float3(.82,.93,.98),float3(.22,.58,.91),pow(saturate(ray.y*1.35),.68));
                float2 cloud = ray.xz*.19/max(.14,ray.y+.08);
                float noise = tex2D(_Materials,cloud).a*.74+tex2D(_Materials,cloud*2.7+.3).a*.26;
                float bright = pow(max(0,dot(ray,Sun)),12);
                sky = lerp(sky,float3(.99,.998,1),smoothstep(.41,.72,noise)*.87);
                return sky+float3(.26,.22,.15)*bright;
            }

            float4 frag(OutputVertex v) : SV_Target
            {
                UNITY_SETUP_STEREO_EYE_INDEX_POST_VERTEX(v);
                float3 n = normalize(v.normal);
                float3 ray = v.point - _WorldSpaceCameraPos * float3(1,1,-1);
                float3 view = -normalize(ray);
                float3 c = v.tint.rgb;
                float a = v.tint.a;
                float2 uv = v.surface.xy;
                int kind = (int)(v.surface.z+.5);
                if (kind==13 && dot(view,n)>0.0) discard;
                if (kind==10)
                {
                    a *= tex2D(_Letters,uv).r;
                    clip(a-.1);
                }
                else if (kind==11) a *= pow(max(0,1-length(uv*2-1)),1.37);
                else if (kind==8) c=Sky(-view);
                else if (kind<7 || kind==12)
                {
                    float4 mat = tex2D(_Materials,uv*.55);
                    if (kind==1)
                    {
                        c *= .81 + mat.r*.22 + tex2D(_Materials,uv*2.65).r*.16;
                        c *= 1-.07*smoothstep(.467,.5,abs(frac(uv.x/3)-.5));
                    }
                    if (kind==2) c *= .54+.81*tex2D(_Materials,uv*float2(.63,1.24)).g;
                    if (kind==3) c *= .94+.115*mat.b;
                    if (kind==5) c *= .89+.11*smoothstep(-1,1,sin(uv.y*241+uv.x*18.85));
                    if (kind==12) c *= .95+.10*tex2D(_Materials,uv*4).r;
                    float diffuse=max(0,dot(n,Sun));
                    float vis=Sunlight(v.point);
                    float3 hemi=lerp(float3(.43,.47,.56),float3(.83,.91,1),n.y*.5+.5);
                    float3 direct=float3(.48,.425,.30)*(diffuse*.87+.13)*vis;
                    float glint=0;
                    if (kind==3 || kind==0 || kind==6)
                    {
                        glint=pow(max(dot(n,normalize(Sun+view)),0),36)*(.06+.39*vis);
                        glint+=pow(1-saturate(abs(dot(n,view))),3)*.075;
                    }
                    if (kind==6)
                    {
                        c+=float3(.07,.12,.17)*smoothstep(-.4,.15,reflect(-view,n).y);
                        c*=.91+.18*mat.r;
                    }
                    c=c*(hemi*.91+direct)+glint;
                    c=lerp(c,float3(.66,.80,.89),min(.32,length(ray)*.0048));
                }
                #ifndef UNITY_COLORSPACE_GAMMA
                c=pow(max(c,0),2.2);
                #endif
                return float4(c,a);
            }
            ENDCG
        }
    }
    FallBack Off
}
