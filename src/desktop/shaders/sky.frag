VARYING vec3 place;
float grain(vec2 at)
{
    return (fract(sin(dot(at, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) / 160.0;
}
void MAIN()
{
    BASE_COLOR = vec4(0.0, 0.0, 0.0, 1.0);
}
void AMBIENT_LIGHT()
{
}
void DIRECTIONAL_LIGHT()
{
}
void SPECULAR_LIGHT()
{
}
void POST_PROCESS()
{
    float rise = normalize(place - CAMERA_POSITION).y;
    COLOR_SUM = vec4(clamp(mix(haze.rgb, zenith.rgb, smoothstep(0.0, 0.42, rise)) + grain(gl_FragCoord.xy), 0.0, 0.995), 1.0);
}
