#version 330 core
layout (location = 0) in vec2 aPos;

void main()
{
    // Convert from normalized grid space (0 to 1) to OpenGL NDC space (-1 to 1)
    gl_Position = vec4(aPos * 2.0 - 1.0, 0.0, 1.0);
}
