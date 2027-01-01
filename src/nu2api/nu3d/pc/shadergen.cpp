// from matohero src/nu2api/nu3d/pc/shadergen.cpp
#include <string.h>

extern "C" {
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nucore/nustring.h"
}
#include "nu2api/nu3d/d3dx9_api.h"
#include "nu2api/nu3d/shadergen.h"

/* The text of the vertex input and output structs (built before the header is written) and
 * what the generation passes note about the effect. */
char shadergen_vertex_input[0x200];
char shadergen_vertex_output[0x200];
int shadergen_flags_b0;
int shadergen_flags_b4;
int shadergen_flags_b8;
int shadergen_flags_bc;
char shadergen_line[0x80];

/* The text the generator writes, a line per string. */
const char *shadergen_strings_0065f330[32] = {
    "float4x4 mtxWorld                 : SEMANTIC_MTXWORLD;",
    "float4 MaterialColor              : SEMANTIC_MATERIALCOLOR;",
    "float4 AlphaAnimUV                : SEMANTIC_ALPHAANIMUV;",
    "float4 BumpAnimUV                 : SEMANTIC_BUMPANIMUV;",
    "float  fFloorLevelY               : SEMANTIC_FLOORLEVELY;",
    "float3 hdrLight1                  : SEMANTIC_HDRLIGHT1;",
    "float1 hdrLight1Falloff           : SEMANTRIC_HDRLIGHTFALLOFF1;",
    "float4 CameraPosition             : SEMANTIC_CAMERAPOSITION;",
    "",
    "shared matrix mtxView             : SEMANTIC_MTXVIEW;",
    "shared matrix mtxProjection       : SEMANTIC_MTXPROJECTION;",
    "shared float4x4 mtxViewProjection : SEMANTIC_MTXVIEWPROJECTION;",
    "shared float4 AmbientColor        : SEMANTIC_AMBIENTCOLOR;",
    "shared float3 colorLight0         : SEMANTIC_COLORLIGHT0;",
    "shared float3 colorLight1         : SEMANTIC_COLORLIGHT1;",
    "shared float3 colorLight2         : SEMANTIC_COLORLIGHT2;",
    "shared float3 dirLight0           : SEMANTIC_DIRLIGHT0;",
    "shared float3 dirLight1           : SEMANTIC_DIRLIGHT1;",
    "shared float3 dirLight2           : SEMANTIC_DIRLIGHT2;",
    "",
    "texture textureDiffuse            : SEMANTIC_TEXTUREDIFFUSE;",
    "",
    "sampler samplerDiffuse =  sampler_state",
    "{",
    "\tTexture = <textureDiffuse>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "\tAddressU  = WRAP;",
    "\tAddressV  = WRAP;",
    "};",
    "",
};

const char *shadergen_strings_0065f3b0[9] = {
    "texture textureBump : SEMANTIC_TEXTUREBUMP;",
    "sampler samplerBump =  sampler_state",
    "{",
    "\tTexture = <textureBump>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "};",
    "",
};

const char *shadergen_strings_0065f3d4[1] = {
    "float4x3 mtxSkinMatrix[16] : SEMANTIC_MTXSKINMATRIX;",
};

const char *shadergen_strings_0065f3d8[23] = {
    "texture textureBump : SEMANTIC_TEXTUREBUMP;",
    "sampler samplerBump = sampler_state",
    "{",
    "\tTexture = <textureBump>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "\tAddressU  = WRAP;",
    "\tAddressV  = WRAP;",
    "};",
    "",
    "texture textureEnv : SEMANTIC_TEXTUREENVCUBE;",
    "samplerCUBE samplerEnv = sampler_state",
    "{",
    "\tTexture = <textureEnv>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "\tAddressU = CLAMP;",
    "\tAddressV = CLAMP;",
    "\tAddressW = CLAMP;",
    "};",
    "",
};

const char *shadergen_strings_0065f434[12] = {
    "texture textureBackBuffer : SEMANTIC_TEXTURE_ENVBACKBUFFER;",
    "",
    "float4x4 mtxEnvMtx : SEMANTIC_MTXENVIRONMENT;",
    "float EnviromentMapStrenth : SEMANTIC_ENVIROMENTMAPSTRENGTH;",
    "",
    "sampler samplerBackBuffer =  sampler_state",
    "{",
    "\tTexture = <textureBackBuffer>;",
    "\tAddressU  = WRAP;",
    "\tAddressV  = WRAP;",
    "};",
    "",
};

const char *shadergen_strings_0065f464[4] = {
    "struct PSOUT",
    "{",
    "\tfloat4 Color[1]\t: COLOR0; // Backbuffer colour.",
    "};",
};

const char *shadergen_strings_0065f474[4] = {
    "struct PSOUT",
    "{",
    "\tfloat4 Color[2]\t: COLOR; // Backbuffer colour, MRT colour.",
    "};",
};

const char *shadergen_strings_0065f484[13] = {
    "float3 Compute3DiffuseLights(float3 Normal)",
    "{",
    "\t// diffuse term for: 3 directional lights + 3 colors + ambient",
    "\t",
    "\tfloat3 Lighting;",
    "\t",
    "\tLighting.xyz  = max(0, dot(dirLight0.xyz, Normal)) * colorLight0.xyz;",
    "\tLighting.xyz += max(0, dot(dirLight1.xyz, Normal)) * colorLight1.xyz;",
    "\tLighting.xyz += max(0, dot(dirLight2.xyz, Normal)) * colorLight2.xyz;",
    "\tLighting.xyz += AmbientColor.xyz;",
    "\t",
    "\treturn Lighting;",
    "}",
};

/* Not used. */
const char *shadergen_strings_0065f4b8[13] = {
    "\t// Apply per pixel lighting from 1 light",
    "\tfloat3 Lighting;",
    "\tLighting  = max(0, dot(pinput.Light0, BumpPixel.xyz)) * colorLight0.xyz;",
    "\tLighting += AmbientColor.xyz;",
    "\tpoutput.Color[0].xyz *= Lighting;",
    "\t",
    "\t// Apply per pixel lighting from 2 lights",
    "\tfloat3 Lighting;",
    "\tLighting  = max(0, dot(pinput.Light0, BumpPixel.xyz)) * colorLight0.xyz;",
    "\tLighting += max(0, dot(pinput.Light1, BumpPixel.xyz)) * colorLight1.xyz;",
    "\tLighting += AmbientColor.xyz;",
    "\tpoutput.Color[0].xyz *= Lighting;",
    "\t",
};

const char *shadergen_strings_0065f4ec[8] = {
    "\t// Apply per pixel lighting from 3 lights",
    "\tfloat3 Lighting;",
    "\tLighting  = max(0, dot(normalize(pinput.Light0), BumpPixel.xyz)) * colorLight0.xyz;",
    "\tLighting += max(0, dot(normalize(pinput.Light1), BumpPixel.xyz)) * colorLight1.xyz;",
    "\tLighting += max(0, dot(normalize(pinput.Light2), BumpPixel.xyz)) * colorLight2.xyz;",
    "\tLighting += AmbientColor.xyz;",
    "\tpoutput.Color[0].xyz *= Lighting;",
    "\t",
};

const char *shadergen_strings_0065f50c[4] = {
    "\t// Modulate surface normal",
    "\tfloat3 Binormal = cross(pinput.Tangent, pinput.Normal.xyz);",
    "\tfloat3 N = pinput.Normal.xyz * BumpPixel.z + pinput.Tangent * BumpPixel.x + Binormal * BumpPixel.y;",
    "",
};

const char *shadergen_strings_0065f51c[3] = {
    "\t// Modulate surface normal",
    "\tfloat3 N = pinput.Normal.xyz * BumpPixel.z + pinput.Tangent * BumpPixel.x + pinput.Binormal * BumpPixel.y;",
    "",
};

const char *shadergen_strings_0065f528[4] = {
    "\t// Calculate environment map contribution",
    "\tfloat3 Reflection = -reflect(pinput.Incident, N);",
    "\tfloat4 embm = texCUBE(samplerEnv, Reflection);",
    "\t",
};

const char *shadergen_strings_0065f538[4] = {
    "\t//\tOutput tangent and incident vector",
    "\toutput.Tangent = Tan;",
    "\toutput.Incident = normalize(CameraPosition.xyz - worldPos.xyz);",
    "\t",
};

const char *shadergen_strings_0065f548[5] = {
    "\t//\tOutput tangent binormal and incident vector",
    "\toutput.Tangent = Tan;",
    "\toutput.Binormal = Bin;",
    "\toutput.Incident = normalize(CameraPosition.xyz - worldPos.xyz);",
    "\t",
};

const char *shadergen_strings_0065f55c[4] = {
    "\t//\tTangent space matrix",
    "\tfloat3x3 matT = float3x3(Tan, Bin, Normal);",
    "\tmatT = transpose(matT);",
    "\t",
};

/* Not used. */
const char *shadergen_strings_0065f56c[5] = {
    "\toutput.Light0 = mul(dirLight0, matT);", "\t", "\toutput.Light0 = mul(dirLight0, matT);",
    "\toutput.Light1 = mul(dirLight1, matT);", "\t",
};

const char *shadergen_strings_0065f580[4] = {
    "\toutput.Light0 = mul(dirLight0, matT);",
    "\toutput.Light1 = mul(dirLight1, matT);",
    "\toutput.Light2 = mul(dirLight2, matT);",
    "\t",
};

const char *shadergen_strings_0065f590[3] = {
    "\tfloat4 spec = saturate((tex2D(samplerSpecular, pinput.UVspec.xy) * SpecularStrength) * 2.0f);",
    "\tpoutput.Color[0].xyz += spec.xyz;",
    "\t",
};

const char *shadergen_strings_0065f59c[1] = {
    "\toutput.UVspec.xy = mul( Normal, mtxSpecularMatrix);\toutput.UVspec.xy += 0.5f;\t",
};

const char *shadergen_strings_0065f5a0[4] = {
    "\t// vertex lighting",
    "\toutput.Color[0].xyz *= Compute3DiffuseLights(Normal);",
    "\toutput.Color[0].w = input.Diffuse.w;",
    "\t",
};

/* Not used. */
const char *shadergen_strings_0065f5b0[4] = {
    "\t// fresnel",
    "\tfloat3 I = normalize(worldPos - CameraPosition);",
    "\toutput.ReflectionFactor = min(fresnelBias + fresnelScale * pow(1 + dot(I, Normal), fresnelPower), 0.5f);",
    "\t",
};

const char *shadergen_strings_0065f5c0[9] = {
    "float4x4 mtxSpecularMatrix : SEMANTIC_MTXSPECULARMATRIX;",
    "float SpecularStrength : SEMANTIC_SPECULARSTRENGTH;",
    "texture textureSpecular : SEMANTIC_TEXTURESPECULAR;",
    "sampler samplerSpecular =  sampler_state",
    "{",
    "    Texture = <textureSpecular>;",
    "    AddressU  = CLAMP;",
    "    AddressV  = CLAMP;",
    "};",
};

const char *shadergen_strings_0065f5e4[5] = {
    "\t// HDR overbrighten.",
    "\tfloat bright = clamp((hdrLight1Falloff - pinput.LightDist) / hdrLight1Falloff, 0, 1) * 5.0f;",
    "\tpoutput.Color[0].x *= (1.0f + bright);",
    "\tpoutput.Color[0].y *= (1.0f + bright);",
    "\tpoutput.Color[0].z *= (1.0f + bright);",
};

const char *shadergen_strings_0065f5f8[8] = {
    "texture textureEnviromentCUBE : SEMANTIC_TEXTUREENVIROMENTCUBE;",
    "samplerCUBE samplerEnviromentCUBE = sampler_state ",
    "{ ",
    "\tTexture = (textureEnviromentCUBE); ",
    "};",
    "float3 PlayerPosition : SEMANTIC_PLAYERPOSITION;",
    "float4 LegoParameters : SEMANTIC_LEGOPARAMETERS;",
    "",
};

const char *shadergen_strings_0065f618[8] = {
    "\t// Lego plastic...",
    "\toutput.View = normalize(worldPos - CameraPosition);",
    "\tCameraPosition.y -= 0.5f;",
    "\tfloat3 camnew = PlayerPosition - CameraPosition;",
    "\tcamnew = normalize(camnew) * 0.5f;",
    "\tcamnew = PlayerPosition - camnew;",
    "\toutput.LocalView = normalize(camnew - worldPos);",
    "\t",
};

const char *shadergen_strings_0065f638[22] = {
    "\t// Lego plastic pixel shader from here...",
    "\tfloat3 reflColor;",
    "\tfloat KrMax = LegoParameters.y;",
    "\tfloat KrMin = LegoParameters.x;",
    "\tfloat fres;",
    "\t",
    "\tfloat3 Vu = normalize(pinput.LocalView);",
    "\tfloat3 Nu = normalize(pinput.Normal.xyz);",
    "\tfloat3 V = normalize(pinput.View); ",
    "\t",
    "\t// Compute strength of fresnel effect for given angle.",
    "\tfloat vdn = 1.0 - abs(dot(V,Nu));",
    "\tfres = KrMin + (KrMax - KrMin) * smoothstep(LegoParameters.z, LegoParameters.w, vdn);",
    "\t// Compute reflected eye vector.",
    "\tfloat3 reflVect = -reflect(Vu,Nu);",
    "\t// Look up reflected vector in cube map and return sampled reflected colour scaled by fresnel term.",
    "\treflColor = fres * texCUBE(samplerEnviromentCUBE,reflVect).xyz;",
    "\t// Add in reflection colour.",
    "\tpoutput.Color[0].xyz += reflColor.xyz;",
    "\tpoutput.Color[0].xyz *= 0.5f;",
    "\t// ...to here",
    "\t",
};

const char *shadergen_strings_0065f690[3] = {
    "\t// Pixel lighting...",
    "\tpoutput.Color[0].xyz *= Compute3DiffuseLights(pinput.Normal.xyz);",
    "\t",
};

const char *shadergen_strings_0065f69c[9] = {
    "// ---------------------------------------------",
    "// sphere enviroment mapping function",
    "// ---------------------------------------------",
    "float2 ComputeEnvMapVector(float4 wpos, float3 normal, float4 campos)",
    "{",
    "\tfloat3 Temp = mul( normal, (float3x3)mtxEnvMtx);",
    "\treturn ( Temp );",
    "}",
    NULL,
};

const char *shadergen_strings_0065f6c0[17] = {
    "\t// Skinning",
    "\tfloat4 worldPos, Temp;",
    "\tfloat3 Normal;",
    "\tfloat4 Temp2 = input.Weights.x + input.Weights.y;",
    "\tTemp2 = 1.0f - Temp2;",
    "\t",
    "\t// Skin position",
    "\tTemp.xyz = mul(input.Position, mtxSkinMatrix[input.BlendIndices.x]);",
    "\tworldPos.xyz = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Position, mtxSkinMatrix[input.BlendIndices.y]);",
    "\tworldPos.xyz += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Position, mtxSkinMatrix[input.BlendIndices.z]);",
    "\tworldPos.xyz += (Temp.xyz * Temp2.xyz);",
    "\tworldPos.w = 1.0f;",
    "\t",
};

const char *shadergen_strings_0065f704[11] = {
    "\t// Skin normal",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.x]);",
    "\tNormal.xyz = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.y]);",
    "\tNormal.xyz += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.z]);",
    "\tNormal.xyz += (Temp.xyz * Temp2);",
    "\tNormal = normalize(Normal);",
    "\t",
};

const char *shadergen_strings_0065f730[11] = {
    "\t// Skin tangent",
    "\tTemp.xyz = mul(input.Tangent, (float3x3)mtxSkinMatrix[input.BlendIndices.x]);",
    "\tfloat3 Tan = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Tangent, (float3x3)mtxSkinMatrix[input.BlendIndices.y]);",
    "\tTan += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Tangent, (float3x3)mtxSkinMatrix[input.BlendIndices.z]);",
    "\tTan += (Temp.xyz * Temp2);",
    "\tTan = normalize(Tan);",
    "\t",
};

const char *shadergen_strings_0065f75c[3] = {
    "\t// Skin binormal",
    "\tfloat3 Bin = cross(Tan, Normal);",
    "\t",
};

const char *shadergen_strings_0065f768[12] = {
    "\t// Skin binormal",
    "\tTemp.xyz = mul(input.Binormal, (float3x3)mtxSkinMatrix[input.BlendIndices.x]);",
    "\tfloat3 Bin = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Binormal, (float3x3)mtxSkinMatrix[input.BlendIndices.y]);",
    "\tBin += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Binormal, (float3x3)mtxSkinMatrix[input.BlendIndices.z]);",
    "\tBin += (Temp.xyz * Temp2);",
    "\tBin = normalize(Bin);",
    "\t",
    NULL,
};

const char *shadergen_strings_0065f798[19] = {
    "\t//  Blending",
    "\tfloat4 worldPos, Temp;",
    "\tfloat3 Normal;",
    "\tfloat4 Temp2 = input.Weights.x + input.Weights.y;",
    "\tTemp2 = 1.0f - Temp2;",
    "\tfloat4 blending = input.Position;",
    "\tblending.xyz += input.BlendOffsets0.xyz;",
    "\t",
    "\t// position",
    "\tTemp.xyz = mul(blending, mtxSkinMatrix[input.BlendIndices.x]);",
    "\tworldPos.xyz = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(blending, mtxSkinMatrix[input.BlendIndices.y]);",
    "\tworldPos.xyz += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(blending, mtxSkinMatrix[input.BlendIndices.z]);",
    "\tworldPos.xyz += (Temp.xyz * Temp2.xyz);",
    "\tworldPos.w = 1.0f;",
    "\t",
};

const char *shadergen_strings_0065f7e4[10] = {
    "\t// Normal blend",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.x]);",
    "\tNormal.xyz = (Temp.xyz * input.Weights.x);",
    "\t",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.y]);",
    "\tNormal.xyz += (Temp.xyz * input.Weights.y);",
    "\t",
    "\tTemp.xyz = mul(input.Normal, (float3x3)mtxSkinMatrix[input.BlendIndices.z]);",
    "\tNormal.xyz += (Temp.xyz * Temp2);",
    "\t",
};

const char *shadergen_strings_0065f80c[7] = {
    "\t// Shadow map",
    "\toutput.UVshadow1 = mul( worldPos, mtxShadowMapTransform1);",
    "\t// Face Attenuation - performs back face culling of shadow receive!",
    "\tfloat3 Shadow_Atten;",
    "\tShadow_Atten = mul( input.Normal, (float3x3)mtxShadowLightWorld1 );",
    "\toutput.UVshadow2.x = max( 0.0f, -Shadow_Atten.zzzz );",
    "\t",
};

const char *shadergen_strings_0065f828[6] = {
    "\t// Shadow code",
    "\tfloat4\tShadow_Atten = pinput.UVshadow1.w <= 0.0 ? 1.0 : tex2Dproj( ShadowMapSampler, pinput.UVshadow1 );",
    "\tShadow_Atten = ( 1.0f - Shadow_Atten ) * pinput.UVshadow2.x;",
    "\tShadow_Atten *= tex2Dproj( ShadowAttenMapSampler, pinput.UVshadow1 );",
    "\tpoutput.Color[0].xyz *= 1.00f - ( 0.25f * Shadow_Atten );",
    "\t",
};

const char *shadergen_strings_0065f840[26] = {
    "float4x4 mtxShadowMapTransform1 : SEMANTIC_MTXSHADOWMAPTRANSFORM1;",
    "float4x4 mtxShadowLightWorld1 : SEMANTIC_MTXSHADOWLIGHTWORLD1;",
    "texture ShadowMap : SEMANTIC_SHADOWMAP;",
    "sampler ShadowMapSampler = sampler_state",
    "{",
    "    Texture = <ShadowMap>;",
    "    MinFilter = Linear;",
    "    MagFilter = Linear;",
    "    MipFilter = None;",
    "    AddressU  = Border;",
    "    AddressV  = Border;",
    "\tBorderColor = 0xffffffff;",
    "};",
    "",
    "texture ShadowAttenMap : SEMANTIC_SHADOWATTENMAP;",
    "sampler ShadowAttenMapSampler = sampler_state",
    "{",
    "\tTexture = <ShadowAttenMap>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = None;",
    "\tAddressU  = Border;",
    "\tAddressV  = Border;",
    "\tBorderColor = 0x00000000;",
    "};",
    "",
};

const char *shadergen_strings_0065f8a8[4] = {
    "\tfloat2 duv = pinput.UV01.xy;",
    "\tfloat4 DiffuseColor = tex2D( samplerDiffuse, duv );",
    "\tfloat4 Reflection\t= tex2D( samplerBackBuffer, pinput.UVemap );",
    "\tpoutput.Color[0]= pinput.Color[0] * ( ( Reflection * EnviromentMapStrenth * 2.0f ) + DiffuseColor ) * 2.0f;",
};

const char *shadergen_strings_0065f8b8[2] = {
    "\tfloat4 Reflection\t= tex2D( samplerBackBuffer, pinput.UVemap );",
    "\tpoutput.Color[0]= pinput.Color[0] * ( Reflection * EnviromentMapStrenth );",
};

const char *shadergen_strings_0065f8c0[9] = {
    "\t// Glass refraction",
    "\toutput.Color[0].xyz = MaterialColor.xyz;",
    "   output.Color[0].w = input.Diffuse.w;",
    "\tfloat3 screenNormal = mul(Normal, mtxViewProjection);",
    "\toutput.UVglass.x = output.Position.x * (1.0f/output.Position.w);",
    "\toutput.UVglass.y = -((output.Position.y) * (1.0f/output.Position.w));",
    "\toutput.UVglass += screenNormal.xy * GlassStrength;",
    "\toutput.UVglass = (output.UVglass * 0.5f) + 0.5f;",
    "\t",
};

const char *shadergen_strings_0065f8e4[5] = {
    "\t// Water refraction",
    ("\toutput.UVglass = ( output.Position.xy + RefractStrength * WaterAttributes.z * mtxWaterTable[input.Index].xy ) * "
     "(1.0f/output.Position.w);"),
    "\toutput.UVglass.y = -output.UVglass.y;",
    "\toutput.UVglass = (output.UVglass * 0.5f) + 0.5f;",
    "\t",
};

const char *shadergen_strings_0065f8f8[4] = {
    "\t// Glass refraction",
    "\tpoutput.Color[0].xyz *= tex2D(samplerBackBuffer, pinput.UVglass);",
    "\tpoutput.Color[0].w = saturate(poutput.Color[0].w * 2.0f);",
    "\t",
};

const char *shadergen_strings_0065f908[7] = {
    "\t// Water refraction",
    "\tfloat2 wuv = pinput.UV01.xy;",
    "\tpoutput.Color[0] = tex2D(samplerBackBuffer, pinput.UVglass);",
    "\tfloat4 dc = tex2D(samplerWater, wuv);",
    "\tpoutput.Color[0].xyz = saturate(lerp(poutput.Color[0].xyz, dc.xyz, saturate(dc.w * 1.5f)));",
    "\tpoutput.Color[0].w = saturate(pinput.Color[0].w * 2.0f);",
    "\t",
};

const char *shadergen_strings_0065f924[7] = {
    "\t// Water refraction with embm",
    "\tfloat2 wuv = pinput.UV01.xy;",
    "\tpoutput.Color[0] = tex2D(samplerBackBuffer, pinput.UVglass);",
    "\tfloat4 dc = 2.0f * pinput.Color[0] * tex2D(samplerWater, wuv);",
    "\tpoutput.Color[0].xyz = saturate((embm * 0.45f - 0.225f) + lerp(poutput.Color[0].xyz, dc.xyz, pinput.Color[0].w * 1.2f));",
    "\tpoutput.Color[0].w = 1.0f;",
    "\t",
};

const char *shadergen_strings_0065f940[4] = {
    "\t// Combine lit material with embm using bumpmap alpha to modulate",
    "\tembm = embm * 1.5f + 0.25f;",
    "\tpoutput.Color[0].xyz = saturate(poutput.Color[0].xyz * lerp(1.0f, embm.xyz, BumpPixel.w));",
    "\t",
};

const char *shadergen_strings_0065f950[8] = {
    "float GlassStrength : SEMANTIC_GLASSSTRENGTH;",
    "texture textureBackBuffer : SEMANTIC_TEXTURE_GLASSWATERBACKBUFFER;",
    "sampler samplerBackBuffer =  sampler_state",
    "{",
    "    Texture = <textureBackBuffer>;",
    "    AddressU  = CLAMP;",
    "    AddressV  = CLAMP;",
    "};",
};

const char *shadergen_strings_0065f970[14] = {
    "float4 WaterAttributes : SEMANTIC_WATERATTRIBUTES;",
    "float RefractStrength : SEMANTIC_REFRACTSTRENGTH;",
    "texture textureWater : SEMANTIC_TEXTUREWATER;",
    "sampler samplerWater =  sampler_state",
    "{",
    "\tTexture = <textureWater>;",
    "\tMinFilter = Linear;",
    "\tMagFilter = Linear;",
    "\tMipFilter = Linear;",
    "\tAddressU  = WRAP;",
    "\tAddressV  = WRAP;",
    "};",
    "",
    "float4 mtxWaterTable[32] : SEMANTIC_MTXWATERTABLE;",
};

const char *shadergen_strings_0065f9a8[1] = {
    "\tinput.Position.y += 0.5f * mtxWaterTable[input.Index].w;",
};

const char *shadergen_strings_0065f9ac[1] = {
    "\toutput.UV01.xy = input.UV0.xy + AlphaAnimUV.xy + (0.05f * WaterAttributes.z * mtxWaterTable[input.Index].xy);",
};

const char *shadergen_strings_0065f9b0[1] = {
    "\toutput.UV01.zw = input.UV1.xy + BumpAnimUV.xy + (0.05f * WaterAttributes.z * mtxWaterTable[input.Index].xy);",
};

const char *shadergen_strings_0065f9b4[1] = {
    "technique TECHNIQUE_BUILTSHADER\n{\n    pass P0\n    {\n\t\tVertexShader = compile vs_2_0 VertexShader();\n\t\tPixelShader = compile "
    "ps_2_0 PixelShader();\n    }\n}\n",
};

const char *shadergen_strings_0065f9b8[1] = {
    "technique TECHNIQUE_BUILTSHADER\n{\n    pass P0\n    {\n\t\tVertexShader = compile vs_1_1 VertexShader();\n\t\tPixelShader = compile "
    "ps_1_1 PixelShader();\n    }\n}\n",
};

/* Appends each of the strings and a newline (size is in bytes). */
void ShaderGenAppendStrings(char *buf, const char **strings, unsigned int size) {
    int i;
    int count = size >> 2;

    for (i = 0; i < count; i++) {
        NuStrCat(buf, (char *)strings[i]);

        NuStrCat(buf, "\n");
    }
}

/* The comment block at the top, with the flags that are set. */
void ShaderGenWriteHeader(char *buf, PCEFFECTINFO *info) {
    int i;
    unsigned int *flags = &info->flags;

    NuStrCat(buf, "//   generated shader\n");
    if (info) {
        NuStrCat(buf, "//     \n");

        NuStrCat(buf, "//  Title:   ");
        NuStrCat(buf, info->name);

        NuStrCat(buf, "\n//       \n");
    }

    NuStrCat(buf, "\n\n//  Parameters..\n\n");
    if ((*flags & 0x10)) {
        NuStrCat(buf, "// alpha fade\n");
    }
    if ((*flags & 0x200)) {
        NuStrCat(buf, "// anim blending\n");
    }
    if ((*flags & 0x80)) {
        NuStrCat(buf, "// bumpmap\n");
    }
    if ((*flags & 0x20000)) {
        NuStrCat(buf, "// embm\n");
    }
    if ((*flags & 0x800)) {
        NuStrCat(buf, "// lego\n");
    }
    if ((*flags & 0x40)) {
        NuStrCat(buf, "// environment map\n");
    }
    if ((*flags >> 16) & 1) {
        NuStrCat(buf, "// environment map layer\n");
    }
    if ((*flags & 0x8)) {
        NuStrCat(buf, "// hdr\n");
    }
    if ((*flags & 0x1)) {
        NuStrCat(buf, "// lighting\n");
    }
    if ((*flags & 0x4)) {
        NuStrCat(buf, "// mrt\n");
    }
    if ((*flags & 0x400)) {
        NuStrCat(buf, "// shadows\n");
    }
    if ((*flags & 0x100)) {
        NuStrCat(buf, "// skinning\n");
    }
    if ((*flags & 0x2)) {
        NuStrCat(buf, "// textures\n");
    }
    if ((*flags & 0x1000)) {
        NuStrCat(buf, "// specular\n");
    }
    if ((*flags & 0x2000)) {
        NuStrCat(buf, "// pixel light\n");
    }
    if ((*flags & 0x4000)) {
        NuStrCat(buf, "// refraction\n");
    }
    if ((*flags & 0x20)) {
        NuStrCat(buf, "// uv anim\n");
    }
    if ((*flags & 0x8000)) {
        NuStrCat(buf, "// water\n");
    }

    NuStrCat(buf, "\n\n");
    for (i = 0; i < 32; i++) {
        NuStrCat(buf, (char *)shadergen_strings_0065f330[i]);
        NuStrCat(buf, "\n");
    }
    if ((*flags & 0x80)) {
        for (i = 0; i < 9; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f3b0[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((*flags & 0x40) || (*flags & 0x10000)) {
        for (i = 0; i < 12; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f434[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((*flags & 0x20000)) {
        for (i = 0; i < 23; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f3d8[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((*flags & 0x1000)) {
        for (i = 0; i < 9; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f5c0[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((*flags & 0x300)) {
        NuStrCat(buf, (char *)shadergen_strings_0065f3d4[0]);
        NuStrCat(buf, "\n");
    }
    if ((*flags & 0x800)) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f5f8[i]);
            NuStrCat(buf, "\n");
        }
        shadergen_flags_bc = 1;
    }
    if ((*flags & 0x400)) {
        for (i = 0; i < 26; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f840[i]);
            NuStrCat(buf, "\n");
        }
        shadergen_flags_bc = 1;
    }
    if ((*flags & 0x4000)) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f950[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((*flags & 0x8000)) {
        for (i = 0; i < 14; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f970[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((*flags & 0x41) || (*flags & 0x12000)) {
        if ((*flags & 0x800) || (!(*flags & 0x80) && !(*flags & 0x20000))) {
            for (i = 0; i < 13; i++) {
                NuStrCat(buf, (char *)shadergen_strings_0065f484[i]);
                NuStrCat(buf, "\n");
            }
        }
        NuStrCat(buf, "\n\n");
    }
    if (((*flags >> 10) | *flags) & 0x40) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f69c[i]);
            NuStrCat(buf, "\n");
        }
        NuStrCat(buf, "\n\n");
    }
    if (*flags & SHADERGEN_MRT) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f474[i]);
            NuStrCat(buf, "\n");
        }
    } else {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f464[i]);
            NuStrCat(buf, "\n");
        }
    }
    NuStrCat(buf, shadergen_vertex_input);
    NuStrCat(buf, "\n");
    NuStrCat(buf, shadergen_vertex_output);
    NuStrCat(buf, "\n");
}

/* Copies the flags of an effect, with those that others imply and without those that the shader model can't do. */
void ShaderGenAdaptDescriptor(PCEFFECTINFO *dst, PCEFFECTINFO *src) {
    *dst = *src;
    if (src->flags & 0x200) {
        dst->flags |= 0x100;
    }
    if (src->flags & 0x20) {
        dst->flags |= 2;
    }
    if (src->flags & 0x40) {
        dst->flags &= ~2;
    }
    if (shader_model == 1) {
        dst->flags &= ~(0x4 | 0x8 | 0x80 | 0x2000 | 0x20000 | 0x40000);
    } else if (shader_model == 2) {
        dst->flags &= ~8;
    }
}

/* The declaration with its register number after it (the line is built in a shared buffer). */
inline char *ShaderGenAppendSemantic(const char *decl, int index, const char *comment) {
    int len;
    int extra;

    extra = 0;
    if (comment) {
        extra = NuStrLen((char *)comment);
    }
    len = NuStrLen((char *)decl);
    if (len < 0x7e - extra) {
        NuStrCpy(shadergen_line, (char *)decl);
        shadergen_line[len] = (char)(index + '0');
        shadergen_line[len + 1] = 0;

        NuStrCat(shadergen_line, ";  //");
        if (comment) {
            NuStrCat(shadergen_line, (char *)comment);
        }
        NuStrCat(shadergen_line, "\n");
    }
    return shadergen_line;
}

/* The vertex shader's input struct. */
void ShaderGenWriteVertexInput(PCEFFECTINFO *info, char *buf) {
    unsigned int *flags = &info->flags;

    NuStrCpy(buf, "\nstruct VSIN_TC1\n");

    NuStrCat(buf, "{\n");

    NuStrCat(buf, "\tfloat4 Position\t\t: POSITION;");
    NuStrCat(buf, "\n");

    NuStrCat(buf, "\tfloat4 Normal\t\t: NORMAL;");
    NuStrCat(buf, "\n");

    NuStrCat(buf, "\tfloat4 Diffuse\t\t: COLOR0;");
    NuStrCat(buf, "\n");

    NuStrCat(buf, "\tfloat2 UV0\t\t\t: TEXCOORD0;");
    NuStrCat(buf, "\n");
    if ((*flags & 0x80) || (*flags & 0x20000)) {
        if (*flags & 0x40000) {
            NuStrCat(buf, "\tfloat2 UV1\t\t\t: TEXCOORD1;");
            NuStrCat(buf, "\n");
        }

        NuStrCat(buf, "\tfloat3 Tangent\t\t: TANGENT;");
        NuStrCat(buf, "\n");
        if (*flags & 0x80000) {
            NuStrCat(buf, "\tfloat3 Binormal\t\t: BINORMAL;");
            NuStrCat(buf, "\n");
        }
    }
    if (*flags & 0x8000) {
        if (*flags & 0x40000) {
            NuStrCat(buf, "\tfloat  Index\t\t: TEXCOORD2;");
            NuStrCat(buf, "\n");
        } else {
            NuStrCat(buf, "\tfloat  Index\t\t: TEXCOORD1;");
            NuStrCat(buf, "\n");
        }
    }
    if ((*flags & 0x100)) {
        NuStrCat(buf, "\tfloat2 Weights\t\t: BLENDWEIGHT0;");
        NuStrCat(buf, "\n");

        NuStrCat(buf, "\tfloat3 BlendIndices\t: BLENDINDICES0;");
        NuStrCat(buf, "\n");
    }
    if ((*flags & 0x200)) {
        NuStrCat(buf, "\tfloat3 BlendOffsets0 : BLENDINDICES1;");
        NuStrCat(buf, "\n");
    }

    NuStrCat(buf, "};\n");
}

/* The vertex output struct (and, with no buffer, what the effect's flags need of it: how many
 * interpolators there will be). Notes in the shared flags what the shaders after it must write. */
int ShaderGenWriteVertexOutput(PCEFFECTINFO *info, char *buf) {
    int index;
    int uvs = 0;
    int lights = 0;
    int count = 0;
    int hdr = 0;
    int envmap = 0;
    int shadows = 0;
    int refraction = 0;
    int lego = 0;
    int specular = 0;
    int mrt = 0;
    int tangent = 0;
    int binormal = 0;
    int incident = 0;

    if (info->flags & SHADERGEN_LIGHTING) {
        shadergen_flags_b4 |= 1;
    }
    if (info->flags & SHADERGEN_TEXTURES) {
        uvs = 1;
        shadergen_flags_b8 = 1;
        count = 1;
    }
    if (info->flags & SHADERGEN_WATER) {
        uvs = 1;
        count = 1;
    }
    if ((info->flags & SHADERGEN_BUMPMAP) || (info->flags & SHADERGEN_EMBM)) {
        uvs = (info->flags & 0x40000) ? 2 : 1;
        shadergen_flags_b8 = 1;
        count = 1;
        lights = 0;
        shadergen_flags_b4 |= 3;
        if (info->flags & 0x81) {
            lights = 3;
        }
        if (info->flags & SHADERGEN_EMBM) {
            tangent = 1;
            binormal = (info->flags >> 19) & 1;
            incident = 1;
        }
    }
    if (info->flags & SHADERGEN_LEGO) {
        count += 2;
        lego = 1;
        shadergen_flags_b4 |= 3;
    }
    if (info->flags & SHADERGEN_SHADOWS) {
        shadows = 2;
        count += 2;
    }
    if (info->flags & SHADERGEN_REFRACTION) {
        refraction = 1;
        shadergen_flags_b4 |= 1;
        count++;
    }
    if (info->flags & SHADERGEN_SPECULAR) {
        shadergen_flags_b4 |= 3;
        specular = 1;
        count++;
    }
    if (info->flags & SHADERGEN_PIXELLIGHT) {
        shadergen_flags_b4 |= 3;
    }
    if (info->flags & SHADERGEN_MRT) {
        mrt = 1;
    }
    if (info->flags & SHADERGEN_HDR) {
        hdr = 1;
    }
    if (info->flags & SHADERGEN_ENVMAP) {
        uvs = 1;
        shadergen_flags_b8 = 1;
        envmap = 1;
        shadergen_flags_b4 |= 1;
    }
    if ((info->flags >> 16) & 1) {
        envmap = 1;
        shadergen_flags_b4 |= 1;
    }
    if (!buf) {
        return count + lights;
    }
    index = 0;

    NuStrCpy(buf, "struct VSOUT\n");
    NuStrCat(buf, "{\n");

    NuStrCat(buf, "\tfloat4 Position\t\t: POSITION;   // Proj vertex");
    NuStrCat(buf, "\n");
    if (!(info->flags & 0x50400) && (!(info->flags & 0x4000) || (info->flags & SHADERGEN_WATER))) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat2 UV01\t\t\t: TEXCOORD", 0,

                          " UV0"));
        index = 1;
    } else if (uvs) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat4 UV01\t\t\t: TEXCOORD", 0,

                          " UV0 and UV1"));
        index = 1;
    }
    if (envmap) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat2 UVemap\t\t: TEXCOORD", index, NULL));
        index++;
    }
    if (shadows >= 1) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat4 UVshadow1\t: TEXCOORD", index, NULL));
        index++;
    }
    if (shadows >= 2) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat  UVshadow2\t: TEXCOORD", index, NULL));
        index++;
    }
    if (specular) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat2 UVspec\t\t: TEXCOORD", index, NULL));
        index++;
    }
    if (refraction) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat2 UVglass\t\t: TEXCOORD", index, NULL));
        index++;
    }
    if (lego) {
        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat3 View\t\t\t: TEXCOORD", index, NULL));
        index++;

        NuStrCat(buf, ShaderGenAppendSemantic("\tfloat3 LocalView\t: TEXCOORD", index, NULL));
        index++;
    }
    if (tangent) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Tangent\t\t: TEXCOORD", index,

                          " Tangent"));
        index++;
    }
    if (binormal) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Binormal\t\t: TEXCOORD", index,

                          " Binormal"));
        index++;
    }
    if (incident) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Incident\t\t: TEXCOORD", index,

                          " EMBM view vector"));
        index++;
    }

    NuStrCat(buf, "\tfloat4 Color[1]\t\t: COLOR0;     // Backbuffer colour");
    NuStrCat(buf, "\n");
    if (lights >= 1) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Light0\t\t: TEXCOORD", index,

                          " Light"));
        index++;
    }
    if (lights >= 2) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Light1\t\t: TEXCOORD", index, " Light"));
        index++;
    }
    if (lights >= 3) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat3 Light2\t\t: TEXCOORD", index, " Light"));
        index++;
    }
    if (hdr) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat1 LightDist\t: TEXCOORD", index,

                          " HDR"));
        index++;
    }
    if (shadergen_flags_b4 > 1 || mrt) {
        NuStrCat(buf, ShaderGenAppendSemantic(

                          "\tfloat4 Normal\t\t: TEXCOORD", index,

                          " Normal | mrt"));
        index++;
    }

    NuStrCat(buf, "\tfloat1 Fog\t\t\t: FOG;   // Fog distance \n");
    NuStrCat(buf, "};\n");
    return index;
}

/* The vertex shader's body. */
void ShaderGenWriteVertexShader(char *buf, PCEFFECTINFO *info) {
    int i;
    unsigned int flags;
    unsigned int *desc_flags = &info->flags;

    NuStrCat(buf, "void VertexShader(in VSIN_TC1 vinput, out VSOUT output)\n{\n\tVSIN_TC1 input = vinput;\n\n");
    if (*desc_flags & SHADERGEN_WATER) {
        NuStrCat(buf, (char *)shadergen_strings_0065f9a8[0]);
        NuStrCat(buf, "\n");
    }
    if (*desc_flags & SHADERGEN_ANIMBLEND) {
        for (i = 0; i < 19; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f798[i]);
            NuStrCat(buf, "\n");
        }
    } else if (*desc_flags & SHADERGEN_SKINNING) {
        ShaderGenAppendStrings(buf, shadergen_strings_0065f6c0, 0x44);
    } else {
        NuStrCat(buf, "\t//\tWorld Transformation\n");

        NuStrCat(buf, "\tfloat4 worldPos = mul(input.Position, mtxWorld);");
        NuStrCat(buf, "\n\n");
    }

    NuStrCat(buf, "\t//\tFog\n");

    NuStrCat(buf, "\tfloat4 FogPos = mul(worldPos, mtxView);\n output.Fog.x = FogPos.w;\n");
    NuStrCat(buf, "\n\n");
    if (shadergen_flags_b4 & 1) {
        flags = *desc_flags;
        if (flags & SHADERGEN_ANIMBLEND) {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f7e4, 0x28);
            if (*desc_flags & SHADERGEN_BUMPMAP) {
                NuStrCat(buf, "\t//\tCopy tangent\n");

                NuStrCat(buf, "\tfloat3 Tan = input.Tangent;");
                NuStrCat(buf, "\n\n");
                if (*desc_flags & 0x80000) {
                    NuStrCat(buf, "\t//\tCopy binormal\n");

                    NuStrCat(buf, "\tfloat3 Bin = input.Binormal;");
                    NuStrCat(buf, "\n\n");
                } else {
                    NuStrCat(buf, "\t//\tGenerate binormal\n");

                    NuStrCat(buf, "\tfloat3 Bin = cross(input.Tangent, input.Normal);");
                    NuStrCat(buf, "\n\n");
                }
            }
        } else if (flags & SHADERGEN_SKINNING) {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f704, 0x2c);
            if ((*desc_flags & SHADERGEN_BUMPMAP) || (*desc_flags & SHADERGEN_EMBM)) {
                ShaderGenAppendStrings(buf, shadergen_strings_0065f730, 0x2c);
                if (*desc_flags & 0x80000) {
                    ShaderGenAppendStrings(buf, shadergen_strings_0065f768, 0x2c);
                } else {
                    ShaderGenAppendStrings(buf, shadergen_strings_0065f75c, 0xc);
                }
            }
        } else {
            if ((flags & SHADERGEN_WATER) && !(flags & 0x21000)) {
                NuStrCat(buf, "\t//\tNormal declaration\n");
                NuStrCat(buf, "\tfloat3 Normal;");
            } else {
                NuStrCat(buf, "\t//\tNormal transformation\n");

                NuStrCat(buf, "\tfloat3 Normal = normalize(mul(input.Normal, (float3x3)mtxWorld));");
            }
            if ((*desc_flags & SHADERGEN_BUMPMAP) || (*desc_flags & SHADERGEN_EMBM)) {
                NuStrCat(buf, "\n\n\t//\tUnskinned tangent\n");

                NuStrCat(buf, "\tfloat3 Tan = normalize(mul(input.Tangent, (float3x3)mtxWorld));\n");
                flags = *desc_flags;
                if (flags & 0x80000) {
                    NuStrCat(buf, "\tfloat3 Bin = normalize(mul(input.Binormal, (float3x3)mtxWorld));\n");
                } else if ((flags & SHADERGEN_LIGHTING) || !(flags & SHADERGEN_EMBM)) {
                    NuStrCat(buf, "\tfloat3 Bin = cross(Tan, Normal);\n");
                }
                NuStrCat(buf, "\n");
            }
        }
    }
    if (*desc_flags & SHADERGEN_EMBM) {
        if (*desc_flags & 0x80000) {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f548, 0x14);
        } else {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f538, 0x10);
        }
    }
    flags = *desc_flags;
    if ((flags & SHADERGEN_BUMPMAP) || ((flags & SHADERGEN_LIGHTING) && (flags & SHADERGEN_EMBM))) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f55c[i]);
            NuStrCat(buf, "\n");
        }
    }
    flags = *desc_flags;
    if ((flags & SHADERGEN_BUMPMAP) || ((flags & SHADERGEN_LIGHTING) && (flags & SHADERGEN_EMBM))) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f580[i]);
            NuStrCat(buf, "\n");
        }
    }

    NuStrCat(buf, "\t//\tProjection Transformation\n");

    NuStrCat(buf, "\toutput.Position = mul(worldPos, mtxViewProjection);");
    NuStrCat(buf, "\n\n");
    if (!(*desc_flags & 0x41) && !(*desc_flags & 0x12000)) {
        NuStrCat(buf, "\t//\tDiffuse colour\n");

        NuStrCat(buf, "\toutput.Color[0] = input.Diffuse;");
        NuStrCat(buf, "\n\n");
    } else {
        NuStrCat(buf, "\t//\tMaterial colour\n");

        NuStrCat(buf, "\toutput.Color[0] = MaterialColor;");
        NuStrCat(buf, "\n\n");
    }
    if (*desc_flags & SHADERGEN_UVANIM) {
        NuStrCat(buf, "\t//\tUV animation\n");

        NuStrCat(buf, "\toutput.UV01.xy = input.UV0 + AlphaAnimUV.xy;");
        NuStrCat(buf, "\n\n");
    } else if (shadergen_flags_b8 && !(*desc_flags & SHADERGEN_WATER)) {
        NuStrCat(buf, "\t//\tUV output\n");

        NuStrCat(buf, "\toutput.UV01.xy = input.UV0;\n");
        NuStrCat(buf, "\n");
        if (*desc_flags & 0x40000) {
            NuStrCat(buf, "\t//\tUV1 output\n");

            NuStrCat(buf, "\toutput.UV01.zw = input.UV1;\n");
            NuStrCat(buf, "\n");
        }
    }
    if (*desc_flags & SHADERGEN_ALPHAFADE) {
        NuStrCat(buf, "\t//\tAlpha fade\n");

        NuStrCat(buf, "\toutput.Color[0].w *= AlphaAnimUV.w;");
        NuStrCat(buf, "\n\n");
    }
    if (*desc_flags & SHADERGEN_MRT) {
        NuStrCat(buf, "\t//\tMrt\n");

        NuStrCat(buf, "\tif((worldPos.y + fFloorLevelY) > 0.0f)\n\t\toutput.Normal.w = 0.0f;\n\telse\n\t\toutput.Normal.w = -(worldPos + "
                      "fFloorLevelY);");
        NuStrCat(buf, "\n\n");
    } else if (shadergen_flags_b4 > 1) {
        NuStrCat(buf, "\t//\tSet Normal.w\n");

        NuStrCat(buf, "\toutput.Normal.w = 0.0f;");
        NuStrCat(buf, "\n\n");
    }
    flags = *desc_flags;
    if (((flags & SHADERGEN_LIGHTING) && !(flags & SHADERGEN_BUMPMAP) && !(flags & SHADERGEN_EMBM)) || (flags & SHADERGEN_ENVMAP) ||
        (flags & SHADERGEN_ENVMAPLAYER)) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f5a0[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (*desc_flags & SHADERGEN_LEGO) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f618[i]);
            NuStrCat(buf, "\n");
        }
    }
    if ((*desc_flags & SHADERGEN_ENVMAP) || (*desc_flags & SHADERGEN_ENVMAPLAYER)) {
        NuStrCat(buf, "\t//\tEnvmap reflection uv\n");

        NuStrCat(buf, "\toutput.UVemap = ComputeEnvMapVector(worldPos, Normal, CameraPosition);");
        NuStrCat(buf, "\n\n");
    }
    if (*desc_flags & SHADERGEN_SPECULAR) {
        NuStrCat(buf, (char *)shadergen_strings_0065f59c[0]);
        NuStrCat(buf, "\n");
    }
    if (*desc_flags & SHADERGEN_SHADOWS) {
        for (i = 0; i < 7; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f80c[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (*desc_flags & SHADERGEN_WATER) {
        NuStrCat(buf, (char *)shadergen_strings_0065f9ac[0]);
        NuStrCat(buf, "\n");
        if (*desc_flags & 0x40000) {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f9b0, 4);
        }
        if (*desc_flags & SHADERGEN_REFRACTION) {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f8e4, 0x14);
        }
    } else {
        if (*desc_flags & SHADERGEN_REFRACTION) {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f8c0, 0x24);
        }
    }
    if (*desc_flags & SHADERGEN_HDR) {
        NuStrCat(buf, "\t//\thdr\n");

        NuStrCat(buf, "\toutput.LightDist = length(worldPos.xyz - hdrLight1.xyz);");
        NuStrCat(buf, "\n\n");
    }
    if (shadergen_flags_b4 & 2) {
        NuStrCat(buf, "\t//\tNormal\n");

        NuStrCat(buf, "\toutput.Normal.xyz = Normal;");
        NuStrCat(buf, "\n");
    }
    if (shadergen_flags_b4 < 2 && (*desc_flags & SHADERGEN_MRT)) {
        NuStrCat(buf, "\t//\tZero Normal.xyz\n");

        NuStrCat(buf, "\toutput.Normal.xyz = 0.0f;");
        NuStrCat(buf, "\n");
    }

    NuStrCat(buf, "}\n\n");
}

/* The pixel shader's body. */
void ShaderGenWritePixelShader(char *buf, PCEFFECTINFO *info) {
    int i;
    int water;
    unsigned int *flags = &info->flags;

    NuStrCat(buf, "PSOUT PixelShader(in VSOUT pinput)\n{\n\tPSOUT poutput;\n");
    NuStrCat(buf, "\n");
    water = (*flags >> 15) & 1;
    if (water && !(*flags & 0x4000)) {
        NuStrCat(buf, "\t//\tTexture pixel\n");

        NuStrCat(buf, "\tfloat2 wuv = pinput.UV01.xy;\n\tpoutput.Color[0] = tex2D(samplerWater, wuv);");
        NuStrCat(buf, "\n\n");
    } else if (!((*flags & 0x4000) && water)) {
        if (*flags & SHADERGEN_TEXTURES) {
            NuStrCat(buf, "\t//\tApply diffuse texture\n");

            NuStrCat(
                buf,
                "\tfloat2 duv = pinput.UV01.xy;\n\tpoutput.Color[0] = saturate((tex2D(samplerDiffuse, duv) * pinput.Color[0]) * 2.0f);");
            NuStrCat(buf, "\n\n");
        } else {
            NuStrCat(buf, "\t//\tApply plain diffuse colour\n");

            NuStrCat(buf, "\tpoutput.Color[0] = pinput.Color[0];");
            NuStrCat(buf, "\n\n");
        }
    }
    if (*flags & SHADERGEN_MRT) {
        NuStrCat(buf, "\t//\tMrt\n");

        NuStrCat(buf, "\tpoutput.Color[1] = pinput.Normal.w;");
        NuStrCat(buf, "\n\n");
    }
    if ((*flags & SHADERGEN_EMBM) || (*flags & SHADERGEN_BUMPMAP)) {
        NuStrCat(buf, "\t//\tSample the bumpmap\n");
        if (*flags & 0x40000) {
            NuStrCat(buf, "\tfloat2 buv = pinput.UV01.zw;\n\tfloat4 BumpPixel = tex2D(samplerBump, buv);\n\tBumpPixel.xyz = (BumpPixel.xyz "
                          "- 0.5f) * 2.0f;\n\n");
        } else {
            NuStrCat(buf, "\tfloat2 buv = pinput.UV01.xy;\n\tfloat4 BumpPixel = tex2D(samplerBump, buv);\n\tBumpPixel.xyz = (BumpPixel.xyz "
                          "- 0.5f) * 2.0f;\n\n");
        }
    }
    if ((*flags & SHADERGEN_BUMPMAP) || ((*flags & SHADERGEN_LIGHTING) && (*flags & SHADERGEN_EMBM))) {
        for (i = 0; i < 8; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f4ec[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (*flags & SHADERGEN_EMBM) {
        if (*flags & 0x80000) {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f51c, 0xc);
        } else {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f50c, 0x10);
        }
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f528[i]);
            NuStrCat(buf, "\n");
        }
        if (!(*flags & SHADERGEN_WATER)) {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f940, 0x10);
        }
    }
    if (*flags & SHADERGEN_SHADOWS) {
        for (i = 0; i < 6; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f828[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (*flags & SHADERGEN_LEGO) {
        for (i = 0; i < 22; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f638[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (*flags & SHADERGEN_PIXELLIGHT) {
        for (i = 0; i < 3; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f690[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (*flags & SHADERGEN_REFRACTION) {
        if (*flags & SHADERGEN_WATER) {
            if (*flags & SHADERGEN_EMBM) {
                ShaderGenAppendStrings(buf, shadergen_strings_0065f924, 0x1c);
            } else {
                ShaderGenAppendStrings(buf, shadergen_strings_0065f908, 0x1c);
            }
        } else {
            ShaderGenAppendStrings(buf, shadergen_strings_0065f8f8, 0x10);
        }
    }
    if (*flags & SHADERGEN_ENVMAP) {
        for (i = 0; i < 4; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f8a8[i]);
            NuStrCat(buf, "\n");
        }
    } else if (*flags & SHADERGEN_ENVMAPLAYER) {
        ShaderGenAppendStrings(buf, shadergen_strings_0065f8b8, 8);
    }
    if (*flags & SHADERGEN_SPECULAR) {
        for (i = 0; i < 3; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f590[i]);
            NuStrCat(buf, "\n");
        }
    }
    if (shadergen_flags_bc) {
        NuStrCat(buf, "\n");

        NuStrCat(buf, "\tpoutput.Color[0].xyz = saturate(poutput.Color[0].xyz * 2);");
        NuStrCat(buf, "\n");
    }
    if (*flags & SHADERGEN_HDR) {
        for (i = 0; i < 5; i++) {
            NuStrCat(buf, (char *)shadergen_strings_0065f5e4[i]);
            NuStrCat(buf, "\n");
        }
    }
    NuStrCat(buf, "\n");
    NuStrCat(buf, "");
    NuStrCat(buf, "\n");

    NuStrCat(buf, "\treturn(poutput);\n}\n\n");
}

/* Sets or clears flags that every effect then gets. */
void FUN_005b5ae0(unsigned int flags, int set) {
    if (set) {
        shadergen_flags_b0 |= flags;
    } else {
        shadergen_flags_b0 &= -1 - flags;
    }
}

/* The whole source of an effect: the adapted flags go through the passes that write the vertex
 * structs, then the header, the vertex shader, the pixel shader and the technique. */
void ShaderGenGenerate(char *buf, PCEFFECTINFO *info) {
    PCEFFECTINFO adapted;

    shadergen_flags_b4 = 0;
    shadergen_flags_b8 = 0;
    shadergen_flags_bc = 0;
    buf[0] = 0;
    ShaderGenAdaptDescriptor(&adapted, info);
    ShaderGenWriteVertexOutput(&adapted, NULL);
    ShaderGenWriteVertexOutput(&adapted, NULL);
    ShaderGenWriteVertexInput(&adapted, shadergen_vertex_input);
    ShaderGenWriteVertexOutput(&adapted, shadergen_vertex_output);
    ShaderGenWriteHeader(buf, &adapted);
    ShaderGenWriteVertexShader(buf, &adapted);
    ShaderGenWritePixelShader(buf, &adapted);
    if (shader_model == 1) {
        NuStrCat(buf, (char *)shadergen_strings_0065f9b8[0]);
    } else {
        NuStrCat(buf, (char *)shadergen_strings_0065f9b4[0]);
    }
}

/* The source of an effect (to a file, when one is given), compiled: the code is copied to the
 * buffer and its size returned. */
extern "C" int ShaderGenCompile(char *file, const void *info, char *buffer, int size) {
    char text[0x2000];
    char dir[0x100];
    char path[0x100];
    PCEFFECTINFO adapted;
    ID3DXEffectCompiler *compiler;
    ID3DXBuffer *code;
    NUFILE fh;
    int result;

    adapted = *(const PCEFFECTINFO *)info;
    adapted.flags |= shadergen_flags_b0;
    text[0] = 0;
    ShaderGenGenerate(text, &adapted);
    if (file != NULL) {
        NuFileGetCurrentDirectory(dir);
        NuStrLen(dir);
        NuFileSetCurrentDirectory("");

        if (strstr(file, ".fx") != NULL) {
            fh = NuFileOpen(file, NUFILE_WRITE);
        } else {
            NuStrCpy(path, path);
            NuStrCat(path, adapted.name);
            NuStrCat(path, ".fx");
            fh = NuFileOpen(path, NUFILE_WRITE);
        }
        NuFileSetCurrentDirectory(dir);
        NuFileWrite(fh, text, NuStrLen(text));
        NuFileClose(fh);
    }
    result = 0;
    if (buffer != NULL) {
        D3DXCreateBuffer(0x80, &code);
        D3DXCreateEffectCompiler(text, NuStrLen(text), NULL, NULL, 0, &compiler, NULL);
        compiler->CompileEffect(0x20, &code, NULL);
        compiler->Release();
        result = code->GetBufferSize();
        NuMemMove(buffer, code->GetBufferPointer(), result);
        code->Release();
    }
    return result;
}
