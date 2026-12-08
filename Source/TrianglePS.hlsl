Texture2D colourTex : register(t0);
SamplerState colourSampler : register(s0);

cbuffer Tint : register(b2)
{
	float4 tint;
};

float4 main(float2 uv : TEXCOORD) : SV_TARGET
{
	return colourTex.Sample(colourSampler, uv) * tint;
}