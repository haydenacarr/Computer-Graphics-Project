#version 330

in vec2 Texture;
in vec3 vNormal;
in vec3 vPosition;
in vec3 vLocalPos;
in float vShellLayer;

out vec4 frag_colour;

uniform sampler2D texture_diffuse1;
uniform sampler2D texture_specular1;
uniform bool hasTexture;
uniform bool hasSpecular;
uniform int shellCount;

uniform vec3 viewPos;
uniform vec4 lightPos[2];
uniform vec3 lightColor[2];

void main() {
    // Shell layer masking
    if (shellCount > 1 && vShellLayer > 0.0) {
        vec3 an = abs(normalize(vNormal));
        vec2 planarUV;
        if(an.y > an.x && an.y > an.z) {
            planarUV = vLocalPos.xz;
        } else if(an.x > an.z) {
            planarUV = vLocalPos.yz;
        } else {
            planarUV = vLocalPos.xy;
        }

        vec2 gridUV = planarUV * 12.0;
        vec2 cell = floor(gridUV);
        vec2 local = fract(gridUV) * 2.0 - 1.0;

        float randLen = fract(sin(dot(cell, vec2(12.9898, 78.233))) * 43758.5453);
        vec2 curl = vec2(sin(vShellLayer * 10.0 + cell.y), cos(vShellLayer * 10.0 + cell.x)) * 0.3 * vShellLayer;

        float radius = (1.0 - vShellLayer) * (0.5 + 0.5 * randLen);
        if (length(local + curl) > radius) discard;
    }

    vec3 normal = normalize(vNormal);
    vec3 viewDir = normalize(viewPos - vPosition);

    vec3 albedo;
    if(hasTexture){
        albedo = pow(texture(texture_diffuse1, Texture).rgb, vec3(2.2));
    } else{
        albedo = vec3(0.7);
    }

    vec3 specMask;
    if (hasSpecular) {
        specMask = texture(texture_specular1, Texture).rgb;
    } else {
        specMask = vec3(1.0);
    }

    // Fresnel rim
    float fresnel = 1.0 - max(0.0, dot(viewDir, normal));
    fresnel = pow(fresnel, 2.0);
    fresnel *= step(0.7, fresnel);

    vec3 totalDiffuse = vec3(0.0);
    vec3 totalSpecular = vec3(0.0);

    for (int i = 0; i < 2; i++) {
        bool isPoint = lightPos[i].w > 0.5;

        vec3 lightDir;
        float dist;
        float attenuation;
        // Point light attenuation (directional lights have none)
        if(isPoint) {
            lightDir = normalize(lightPos[i].xyz - vPosition);
            dist = length(lightPos[i].xyz - vPosition);
            attenuation = 1.0 / (1.0 + 0.09 * dist + 0.032 * dist * dist);
        } else {
            lightDir = normalize(lightPos[i].xyz);
            dist = 0.0;
            attenuation = 1.0;
        }

        // Diffuse bands
        float dp = max(0.0, dot(lightDir, normal));
        float fullShadow = smoothstep(0.5, 0.505, dp);
        float partialShadow = mix(0.5, 1.0, smoothstep(0.65, 0.655, dp));
        dp = min(partialShadow, fullShadow);

        totalDiffuse += dp * lightColor[i] * attenuation;

        // Phong specular
        vec3 r = normalize(reflect(-lightDir, normal));
        float phongValue = pow(max(0.0, dot(viewDir, r)), 128.0);
        vec3 spec = smoothstep(0.5, 0.51, vec3(phongValue)) * specMask;

        totalSpecular += spec * lightColor[i] * attenuation;
    }

    vec3 ambient = vec3(1.0);
    vec3 lighting = ambient * (fresnel + 0.2) + totalDiffuse * 0.8;
    vec3 colour = albedo * lighting + totalSpecular;

    frag_colour = vec4(pow(colour, vec3(1.0 / 2.2)), 1.0);
}
