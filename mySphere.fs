


//!!WARNING!!!
//THIS SHADER WAS BUILT BY AI COMPLETLY 

#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform vec3 viewPos;
uniform vec3 objectColor;

uniform bool noLighting;
uniform bool hasTexture;
uniform sampler2D texture_diffuse;

uniform bool isSun;
uniform bool unlit;

// SUN LIGHT
uniform vec3 sunPos;
uniform vec3 sunColor;
uniform float sunIntensity;

// MOON LIGHT
uniform vec3 moonPos;
uniform vec3 moonColor;
uniform float moonIntensity;

uniform float moonConstant;
uniform float moonLinear;
uniform float moonQuadratic;

void main()
{
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 finalColor = vec3(0.0);

    vec3 baseColor = objectColor;
    if (hasTexture)
        baseColor = texture(texture_diffuse, TexCoord).rgb;

 
    if (isSun)
    {
        FragColor = vec4(baseColor * 2.0, 1.0);
        return;
    }

    if (unlit) 
    {
    vec3 baseColor = hasTexture ? texture(texture_diffuse, TexCoord).rgb : objectColor;
    FragColor = vec4(baseColor, 1.0);
    return;
    }

    if (noLighting) 
    {
    FragColor = vec4(objectColor, 1.0);
    return;
    }

    vec3 sunDir = normalize(sunPos - FragPos);
    float diffSun = max(dot(norm, sunDir), 0.0);
    vec3 diffuseSun = sunColor * diffSun * sunIntensity;

    vec3 moonDir = normalize(moonPos - FragPos);
    float diffMoon = max(dot(norm, moonDir), 0.0);
    float dist = length(moonPos - FragPos);
    float attenuation = 1.0 / (moonConstant + moonLinear * dist + moonQuadratic * dist * dist);
    vec3 diffuseMoon = moonColor * diffMoon * moonIntensity * attenuation;

    finalColor = (diffuseSun + diffuseMoon) * baseColor;

    FragColor = vec4(finalColor, 1.0);
}
