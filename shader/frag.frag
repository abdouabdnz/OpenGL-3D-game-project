#version 330 core

in vec3 Vcolor;
in vec3 Vnormal;
in vec2 Vtexture;
in vec3 Vpos;
in vec3 FragPos;
out vec3 color;

//texture samplers
uniform sampler2D texture_diffuse1;
uniform sampler2D texture_specular1;
uniform sampler2D texture_emissive1;
uniform bool hasEmissiveTexture;  

uniform vec3 lightColor;
uniform vec3 lightPos;

///LIGHHT/////////////
struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
};

#define MAX_POINT_LIGHTS 4
#define MAX_SPOT_LIGHTS 40
uniform int numPointLights;
uniform int numSpotLights;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform SpotLight spotLights[MAX_SPOT_LIGHTS];


// enfin drtu wmkhdmtch bih
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    
    // Diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    
    // Specular
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    
    // Attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);
    
    vec3 ambient = light.color * 0.1 * light.intensity;
    vec3 diffuse = light.color * diff * light.intensity;
    vec3 specular = light.color * spec * light.intensity;
    
    return (ambient + diffuse + specular) * attenuation;
}

// Function to calculate spotlight contribution
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    
    // Spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    
    // Diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    
    // Specular
    vec3 reflectDir = reflect(-lightDir, normal);
//    vec4 specularTex = texture(texture_specular1, Vtexture);
//    if (specularTex.r == 0.0 && specularTex.g == 0.0 && specularTex.b == 0.0) {
//    specularTex = vec4(0.5, 0.5, 0.5, 1.0); // Neutral specular reflection
//}
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);


    // Attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);
    
    vec3 ambient = light.color * 0.1 * light.intensity;
    vec3 diffuse = light.color * diff * light.intensity;
    vec3 specular = light.color * spec /* * specularTex.rgb */ * light.intensity ;
    return (ambient + diffuse +  specular) * attenuation * intensity;
}



float ambientIntens = 0.1;
float diffusIntens = 0.3;

void main()
{
//direction w normal
vec3 viewDir = normalize(Vpos- FragPos);
vec3 lightDir = normalize(lightPos - FragPos);
vec3 normal = normalize(Vnormal);

//values ta3 ambient wdiffuse
vec3 ambient= lightColor * ambientIntens;
float diff = max(dot(normal, lightDir), 0.0);
vec3 diffuse = diff * lightColor * diffusIntens ;
vec3 result = vec3(0.0);


//SpotLight
        //spotlights contribution to lighting
    for(int i = 0; i < numSpotLights; i++)
        result += CalcSpotLight(spotLights[i], normal, FragPos, viewDir);
        //pointlights contribution (but enfin mkhdmtch bihum)
    for(int i = 0; i < numPointLights; i++)
        result += CalcPointLight(pointLights[i], normal, FragPos, viewDir);


//color = Vcolor;
    vec3 diffuseTex = texture(texture_diffuse1, Vtexture).rgb;
	color =(ambient+diffuse) * diffuseTex * Vcolor ; //specular effect yji m3a spotlight
    result *= diffuseTex;
    color = color + result ;

// en cas emmission we add effect
    if(hasEmissiveTexture) {
    vec3 emmisive = texture(texture_emissive1, Vtexture).rgb;
    float emissionIntensity = length(emmisive);
    vec3 e =  vec3(texture(texture_diffuse1, Vtexture) * vec4(emmisive,1));
    if (emissionIntensity > 0.1) color += e;
    }

}
