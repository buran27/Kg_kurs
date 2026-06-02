varying vec4 vColor;

uniform float Time;
uniform float Intensity;

void main(void)
{
    float pulse = 0.75 + 0.25 * sin(Time * 8.0);

    vec3 color = vColor.rgb * Intensity * pulse;
    float alpha = vColor.a;

    gl_FragColor = vec4(color, alpha);
}