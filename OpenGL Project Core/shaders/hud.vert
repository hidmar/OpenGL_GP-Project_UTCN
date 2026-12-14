#version 410 core

layout(location = 0) in vec2 vQuadUV; //quad uv

out vec2 fUV;

uniform vec4 uRectNDC; //left, top, right, bottom ndc

void main()
{
    float ndcX = mix(uRectNDC.x, uRectNDC.z, vQuadUV.x);
    float ndcY = mix(uRectNDC.y, uRectNDC.w, vQuadUV.y);
    gl_Position = vec4(ndcX, ndcY, 0.0, 1.0);
    fUV = vQuadUV;
}
