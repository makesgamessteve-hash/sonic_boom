// Volumetric height fog: marches from the camera to the first surface (water included), with sun
// shafts through the shadow map, sky light and the glow of point lights. Output is blended over the
// lit scene as (in-scattered light, transmittance) with glBlendFunc(GL_ONE, GL_SRC_ALPHA).
in vec2 v_uv;
uniform sampler2D u_depth;
uniform sampler2DShadow u_shadow;
uniform mat4 u_inv_viewproj;
uniform mat4 u_shadow_vp;
uniform vec3 u_cam;
uniform vec3 u_sun_dir;
uniform vec3 u_sun_col;
uniform vec3 u_sky;
uniform vec4 u_fog;        // rgb scattering color (albedo), a density at height 0
uniform float u_fog_height; // density falloff per metre of height
uniform float u_fog_noise;  // 0..1 strength of drifting wisps
uniform float u_time;
uniform int u_steps;
uniform int u_nlights;
uniform vec4 u_lpos[32];
uniform vec4 u_lcol[32];
out vec4 o_color;

float hash(vec3 p) {
  p = fract(p * 0.3183099 + 0.1) * 17.0;
  return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

float noise(vec3 x) {
  vec3 i = floor(x), f = fract(x);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(mix(hash(i), hash(i + vec3(1, 0, 0)), f.x), mix(hash(i + vec3(0, 1, 0)), hash(i + vec3(1, 1, 0)), f.x), f.y),
             mix(mix(hash(i + vec3(0, 0, 1)), hash(i + vec3(1, 0, 1)), f.x), mix(hash(i + vec3(0, 1, 1)), hash(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}

float density(vec3 p) {
  float d = u_fog.a * exp(-max(p.y, 0.0) * u_fog_height);
  float wisps = noise(p * 0.15 + vec3(u_time * 0.2, u_time * 0.03, u_time * 0.07)) * 2.0 - 1.0;
  return max(d * (1.0 + u_fog_noise * wisps), 0.0);
}

float sun_visible(vec3 p) {
  vec4 s = u_shadow_vp * vec4(p, 1.0);
  vec3 c = s.xyz / s.w * 0.5 + 0.5;
  if (c.x <= 0.0 || c.x >= 1.0 || c.y <= 0.0 || c.y >= 1.0 || c.z >= 1.0) return 1.0;
  return texture(u_shadow, c);
}

void main() {
  float d = texture(u_depth, v_uv).r;
  vec4 wp = u_inv_viewproj * vec4(v_uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
  vec3 ray = wp.xyz / wp.w - u_cam;
  float len = length(ray);
  vec3 dir = ray / len;
  len = min(len, 150.0);
  float ds = len / float(u_steps);
  // per-pixel jitter (interleaved gradient noise) trades banding for fine grain the dither hides
  float jitter = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
  float g = 0.5, c = dot(dir, u_sun_dir);
  float phase = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * c, 1.5); // Henyey-Greenstein * 4pi
  vec3 light = vec3(0.0);
  float trans = 1.0;
  for (int i = 0; i < 64; i++) {
    if (i >= u_steps) break;
    vec3 x = u_cam + dir * (float(i) + jitter) * ds;
    float s = density(x);
    vec3 S = u_sun_col * (sun_visible(x) * phase + 0.15) + u_sky;
    for (int j = 0; j < 32; j++) {
      if (j >= u_nlights) break;
      vec3 l = u_lpos[j].xyz - x;
      float r2 = dot(l, l), rad2 = u_lpos[j].w * u_lpos[j].w;
      if (r2 < rad2) S += u_lcol[j].rgb * (1.0 - r2 / rad2) / (r2 + 1.0) * 4.0;
    }
    float a = exp(-s * ds);
    light += trans * (1.0 - a) * S * u_fog.rgb;
    trans *= a;
  }
  o_color = vec4(light, trans);
}
