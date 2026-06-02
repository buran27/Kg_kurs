varying vec4 vColor;

void main(void)
{
    gl_Position = ftransform();
    vColor = gl_Color;
}