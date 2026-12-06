// Written by Mohamed

// This contains parameters, etc that all shaders have available
// All shaders should include this
#include "common.hlsl"

float4 main(PS_INPUT i) : COLOR
{
	float2 uv = i.uv;
	float radius = max(Constants0.x, 0.0);
	float strength = saturate(Constants0.y);
	float redBoost = max(Constants0.z, 0.0);
	float2 px = TexBaseSize * radius;
	float4 original = tex2D(TexBase, uv);
	float4 blur = original * 0.20;

	blur += tex2D(TexBase, uv + float2(px.x, 0.0)) * 0.10;
	blur += tex2D(TexBase, uv - float2(px.x, 0.0)) * 0.10;
	blur += tex2D(TexBase, uv + float2(0.0, px.y)) * 0.10;
	blur += tex2D(TexBase, uv - float2(0.0, px.y)) * 0.10;
	blur += tex2D(TexBase, uv + px) * 0.10;
	blur += tex2D(TexBase, uv - px) * 0.10;
	blur += tex2D(TexBase, uv + float2(px.x, -px.y)) * 0.10;
	blur += tex2D(TexBase, uv + float2(-px.x, px.y)) * 0.10;

	blur.r *= 1.0 + redBoost;
	blur.g *= 1.0 + redBoost * 0.15;

	float4 result = lerp(original, blur, strength);
	result.a = original.a;

	return result;
}
