varying vec3 vNormal;
varying vec3 vPosition;
varying vec2 vTexCoord;

uniform sampler2D tex;
uniform vec3 lightPosView;
uniform float ambientPower;
uniform float specPower;

void main(void)
{
    vec3 N = normalize(vNormal);
    vec3 L = normalize(lightPosView - vPosition);
    vec3 V = normalize(-vPosition);
    vec3 R = reflect(-L, N);

    vec4 texColor = texture2D(tex, vTexCoord);

    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(R, V), 0.0), 32.0) * specPower;

    vec3 ambient = texColor.rgb * ambientPower;
    vec3 diffuse = texColor.rgb * diff;
    vec3 specular = vec3(0.7, 0.85, 1.0) * spec;

    vec3 finalColor = ambient + diffuse + specular;

    gl_FragColor = vec4(finalColor, texColor.a);
}