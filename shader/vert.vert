#version 330 core

layout(location = 0) in vec3 VertexPosition ;
layout(location = 1) in vec3 VertexColor ;
layout(location = 2) in vec3 VertexNormals;
layout(location = 3) in vec2 VertexTexture;
out vec3 Vcolor;
out vec3 Vnormal;
out vec2 Vtexture;
out vec3 Vpos;
out vec3 FragPos;
uniform mat4 MVP;
uniform mat4 model;
void main()
{
	//gl_Position.xyz = VertexPosition ;
	gl_Position =MVP * vec4(VertexPosition, 1.0);
	Vpos = vec3(gl_Position);
	FragPos = vec3(model * vec4(VertexPosition, 1.0));
	Vcolor = VertexColor;
	Vtexture = VertexTexture;
	Vnormal = normalize(mat3(model) * VertexNormals);
	//Vnormal = mat3(transpose(inverse(model))) * VertexNormals;
}
