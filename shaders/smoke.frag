#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D smokeTexture;
uniform vec3 smokeColor;

void main()
{
    // The texture only has one channel (GL_RED) that stores our float density
    float density = texture(smokeTexture, TexCoord).r;
    
    // Map the density to a color (Sebastian Lague style neon colors)
    // You can multiply the density by a chosen color.
    FragColor = vec4(smokeColor * density, 1.0);
}
