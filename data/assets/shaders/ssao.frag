// Screen-space ambient occlusion from depth and normals, 8 samples, no blur (the low resolution hides noise).
in vec2 v_uv;
uniform sampler2D u_depth;
uniform sampler2D u_normal;
uniform mat4 u_viewproj;
uniform mat4 u_inv_viewproj;
out vec4 o_ao;

vec3 world_at(vec2 uv, float d) {
  vec4 p = u_inv_viewproj * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
  return p.xyz / p.w;
}

void main() {
  float d = texture(u_depth, v_uv).r;
  if (d >= 1.0) { o_ao = vec4(1.0); return; }
  vec3 p = world_at(v_uv, d);
  vec3 n = normalize(texture(u_normal, v_uv).xyz * 2.0 - 1.0);
  // per-pixel rotation from interleaved gradient noise
  float a = 6.2831853 * fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
  vec3 t = normalize(abs(n.y) < 0.99 ? cross(n, vec3(0.0, 1.0, 0.0)) : cross(n, vec3(1.0, 0.0, 0.0)));
  vec3 b = cross(n, t);
  float occ = 0.0;
  for (int i = 0; i < 8; i++) {
    float fi = float(i);
    float ang = a + fi * 2.39996;
    float r = 0.15 + 0.6 * (fi + 0.5) / 8.0;
    vec3 s = p + (t * cos(ang) + b * sin(ang)) * r * 0.8 + n * r * 0.6;
    vec4 c = u_viewproj * vec4(s, 1.0);
    vec3 ndc = c.xyz / c.w;
    vec2 suv = ndc.xy * 0.5 + 0.5;
    float sd = texture(u_depth, suv).r;
    vec3 sp = world_at(suv, sd);
    float range = smoothstep(0.0, 1.0, 0.8 / max(length(sp - p), 0.001));
    occ += (sd < ndc.z * 0.5 + 0.5 - 0.0002 ? 1.0 : 0.0) * range;
  }
  o_ao = vec4(vec3(1.0 - occ / 8.0 * 0.85), 1.0);
}
