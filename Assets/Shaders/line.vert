#version 150 core
in vec2 position;
in vec4 colour;
out vec4 shade;

void main()
{
    shade = colour;
    gl_Position = vec4(position, 0.0, 1.0);
}
