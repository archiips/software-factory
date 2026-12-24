VARYING vec3 place;
float lit = 1.0;
float grain(vec2 at)
{
    return (fract(sin(dot(at, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) / 160.0;
}
void MAIN()
{
    BASE_COLOR = vec4(0.0, 0.0, 0.0, 1.0);
    ROUGHNESS = 1.0;
    SPECULAR_AMOUNT = 0.0;
}
void AMBIENT_LIGHT()
{
}
void DIRECTIONAL_LIGHT()
{
    lit = min(lit, SHADOW_CONTRIB);
}
void SPECULAR_LIGHT()
{
}
void POST_PROCESS()
{
    float reach = length(place.xz);
    float pool = 1.0 - smoothstep(4.0, 42.0, reach);
    vec3 ground = mix(haze.rgb, tint.rgb, pool);
    ground *= mix(1.0 - shade, 1.0, lit);
    COLOR_SUM = vec4(clamp(ground + grain(gl_FragCoord.xy), 0.0, 0.995), mix(1.0, 1.0 - gloss, 1.0 - smoothstep(16.0, 34.0, reach)));
}
