varying vec3 vNormal;
varying vec3 vPosition;
varying vec2 vTexCoord;

void main(void)
{
    vec4 posView = gl_ModelViewMatrix * gl_Vertex;

    vPosition = posView.xyz;
    vNormal = normalize(gl_NormalMatrix * gl_Normal);
    vTexCoord = gl_MultiTexCoord0.xy;

    gl_Position = ftransform();
}