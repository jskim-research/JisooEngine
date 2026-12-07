cbuffer DrawConstants : register(b0)
{
    row_major float4x4 WorldViewProjection;
    float4 BaseColor;
};

struct FVertexInput
{
    float3 Position : POSITION;
};

struct FVertexOutput
{
    float4 Position : SV_Position;
};

FVertexOutput VSMain(FVertexInput Input)
{
    FVertexOutput Output;
    Output.Position = mul(float4(Input.Position, 1.0f), WorldViewProjection);
    return Output;
}

// 렌더 타겟(R8G8B8A8_UNORM)은 sRGB 인코딩된 값을 저장한다.
// BaseColor는 Linear이며, Linear->sRGB 변환은 이 최종 출력에서만 한다.
float3 LinearToSRGB(float3 Linear)
{
    float3 Low = Linear * 12.92f;
    float3 High = 1.055f * pow(max(Linear, 0.0f), 1.0f / 2.4f) - 0.055f;
    return lerp(High, Low, step(Linear, 0.0031308f));
}

float4 PSMain(FVertexOutput Input) : SV_Target0
{
    return float4(LinearToSRGB(BaseColor.rgb), BaseColor.a);
}
