// Soft round puffs with a little per-particle noise, faded where they touch geometry.
in vec2 v_q;
in vec4 v_color;
in float v_seed;
uniform sampler2D u_depth;
uniform vec2 u_low;
out vec4 o_color;

float linear_depth(float d) {
  float n = 0.1, f = 400.0, z = d * 2.0 - 1.0;
  return 2.0 * n * f / (f + n - z * (f - n));
}

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

float noise(vec2 x) {
  vec2 i = floor(x), f = fract(x);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

void main() {
  float r = length(v_q);
  if (r >= 1.0) discard;
  float a = smoothstep(1.0, 0.2, r) * (0.6 + 0.4 * noise(v_q * 2.5 + v_seed * 31.0));
  float scene = linear_depth(texture(u_depth, gl_FragCoord.xy / u_low).r);
  a *= clamp((scene - linear_depth(gl_FragCoord.z)) * 2.0, 0.0, 1.0);
  o_color = v_color * a;
}
