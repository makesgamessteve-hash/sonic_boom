// Bloom, tonemapping (ACES fit), gamma, ordered dithering and vignette; the low-res image is
// read per texel so its pixels stay crisp at any window size, the bloom comes from its mipmaps.
in vec2 v_uv;
uniform sampler2D u_hdr;
uniform vec2 u_low;
uniform float u_dither;
uniform float u_exposure;
uniform float u_bloom;
out vec4 o_color;

vec3 aces(vec3 x) {
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

float bayer4(vec2 p) {
  int x = int(mod(p.x, 4.0)), y = int(mod(p.y, 4.0));
  int i = x + y * 4;
  // 4x4 Bayer matrix, row-major
  float m[16] = float[16](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);
  return m[i] / 16.0 - 0.5;
}

void main() {
  vec2 px = floor(v_uv * u_low);
  vec3 c = texelFetch(u_hdr, ivec2(px), 0).rgb;
  vec3 glow = vec3(0.0);
  for (int i = 2; i <= 6; i++) glow += textureLod(u_hdr, (px + 0.5) / u_low, float(i)).rgb;
  c = mix(c, glow / 5.0, u_bloom * 0.15) * u_exposure;
  c = pow(aces(c), vec3(1.0 / 2.2));
  vec2 q = v_uv - 0.5;
  c *= 1.0 - dot(q, q) * 0.6;
  c += bayer4(px) * u_dither / 32.0;      // dither before 5-bit-ish quantization
  c = floor(c * 32.0 + 0.5) / 32.0;
  o_color = vec4(c, 1.0);
}
