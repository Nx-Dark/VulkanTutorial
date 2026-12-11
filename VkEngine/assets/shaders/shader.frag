#version 450

layout(location = 0) out vec4 out_color;

layout(location = 0) in vec3 v_FragColor;

void main()
{
	out_color = vec4(v_FragColor, 1.0f);
}