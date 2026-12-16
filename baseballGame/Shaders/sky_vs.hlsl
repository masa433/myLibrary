//頂点シェーダーを使用してフルスクリーン三角形を描画するためのシェーダーコード

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};

//頂点シェーダーのエントリーポイント
VS_OUTPUT main(uint vertexID : SV_VertexID)
{
    VS_OUTPUT output;

    // フルスクリーン三角形の頂点座標を計算
    //0: 左上、1: 右上、2: 下
    float2 ndc = float2(
        (vertexID == 2) ?  3.0f : -1.0f,
        (vertexID == 1) ? -3.0f :  1.0f
    );

    output.position = float4(ndc, 0.999f, 1.0f); // クリップ空間の座標を設定
    output.texcoord = ndc * float2(0.5f, -0.5f) + 0.5f; // テクスチャ座標を計算

    return output; // 出力構造体を返す
}
