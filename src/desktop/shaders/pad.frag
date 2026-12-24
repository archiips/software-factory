VARYING vec3 place;
float lit = 1.0;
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
float contact(vec2 at, vec4 spot, vec2 along)
{
    vec2 d = at - spot.xy;
    vec2 q = vec2(dot(d, along), dot(d, vec2(-along.y, along.x))) / spot.zw;
    return exp(-dot(q, q) * 1.6);
}
float outline(vec2 at)
{
    float corner = at.x < 0.0 ? (at.y < 0.0 ? corners.x : corners.w) : (at.y < 0.0 ? corners.y : corners.z);
    vec2 q = abs(at) - tile + corner;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - corner;
}
float grain(vec2 at)
{
    return (fract(sin(dot(at, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) / 160.0;
}
void POST_PROCESS()
{
    vec2 at = place.xz - centre;
    float edge = outline(at);
    float soft = fwidth(edge) * 0.75;
    float line = mix(0.018, 0.05, chosen);
    float ring = 1.0 - smoothstep(line, line + soft, abs(edge + 0.06));
    float body = 1.0 - smoothstep(-soft, soft, edge);
    vec3 ground = mix(fill.rgb, fill.rgb * sheen, smoothstep(-tile.y, tile.y, at.y));
    ground = mix(ground, rim.rgb, glow * smoothstep(-0.9, 0.0, edge) * 0.5);
    ground = mix(ground, rim.rgb, ring);
    float dark = max(contact(at, foot, facing) * 0.75, contact(at, base, facing) * 0.42);
    ground *= (1.0 - dark * depth) * mix(1.0 - shade, 1.0, lit);
    COLOR_SUM = vec4(clamp(ground + grain(gl_FragCoord.xy), 0.0, 0.995), body * 0.97);
}
