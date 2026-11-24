#version 330 core
out vec4 FragColor;

in vec2 TexCoords;
in vec3 Normal;    
in vec3 FragPos;  

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;
    sampler2D texture_normal1;
    vec3 color_diffuse;
};

uniform Material material;
uniform int useTexture;
uniform vec3 viewPos;
void main()
{
    vec3 lightColor = vec3(1.0, 1.0, 1.0); 
    vec3 lightDir = normalize(viewPos - FragPos);
    
    float ambientStrength = 0.3;
    vec3 ambient = ambientStrength * lightColor;
  	
    vec3 norm = normalize(Normal);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;
    
    vec4 baseColor;
    if (useTexture == 1) {
        baseColor = texture(material.texture_diffuse1, TexCoords) * vec4(material.color_diffuse, 1.0);
    } else {
        baseColor = vec4(material.color_diffuse, 1.0);
    }
    
    vec3 finalColor = (ambient + diffuse) * baseColor.rgb;
    
    FragColor = vec4(finalColor, baseColor.a);
}