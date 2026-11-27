#version 460 core
in vec2 v_TexCoord;

struct Material
{
    int hasOpacityMap;
};
uniform Material  u_Material;
uniform sampler2D u_OpacityMap;

void main()
{
    if (u_Material.hasOpacityMap == 1)
    {
        if (texture(u_OpacityMap, v_TexCoord).r < 0.5)
        {
            discard;
        }
    }
}