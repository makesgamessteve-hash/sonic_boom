// Deferred lighting: sun with soft shadows, sky/ground ambient, point lights, emissive, sky.
// Fog is added afterwards by fog.frag, so water and the sky get the same fog as geometry.
in vec2 v_uv;
uniform sampler2D u_albedo;
uniform sampler2D u_normal;
uniform sampler2D u_emissive;
uniform sampler2D u_depth;
uniform sampler2D u_ssao;
uniform sampler2DShadow u_shadow;
uniform mat4 u_inv_viewproj;
uniform mat4 u_shadow_vp;
uniform vec3 u_cam;
uniform vec3 u_sun_dir;
uniform vec3 u_sun_col;
uniform vec3 u_sky;
uniform vec3 u_ground;
uniform vec4 u_fog;        // rgb color, a density
uniform float u_time;
uniform int u_nlights;
uniform vec4 u_lpos[32];   // xyz, radius
uniform vec4 u_lcol[32];
out vec4 o_color;

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

float noise(vec2 x) {
  vec2 i = floor(x), f = fract(x);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

vec3 sky(vec3 dir) {
  float h = dir.y;
  vec3 haze = u_fog.rgb * (u_sky + u_sun_col * 0.15); // the fog's own lighting, as in fog.frag
  vec3 c = mix(haze, u_sky, smoothstep(-0.05, 0.45, h));
  c = mix(c, u_ground * 0.5, smoothstep(0.0, -0.3, h));
  float sd = max(dot(dir, u_sun_dir), 0.0);
  c += u_sun_col * (pow(sd, 900.0) * 30.0 + pow(sd, 12.0) * 0.25);
  // drifting clouds on a plane overhead: three octaves of value noise
  vec2 uv = dir.xz / max(h, 0.05) * 1.5 + vec2(u_time * 0.01, u_time * 0.004);
  float n = noise(uv) * 0.55 + noise(uv * 2.1) * 0.3 + noise(uv * 4.3) * 0.15;
  float cover = smoothstep(0.5, 0.8, n) * smoothstep(0.02, 0.25, h);
  vec3 cloud = u_sky * 0.8 + u_sun_col * (0.25 + 0.35 * pow(sd, 4.0));
  return mix(c, cloud, cover * 0.8);
}

float shadow_at(vec3 p, vec3 n) {
  vec4 s = u_shadow_vp * vec4(p + n * 0.08, 1.0);
  vec3 c = s.xyz / s.w * 0.5 + 0.5;
  if (c.x <= 0.0 || c.x >= 1.0 || c.y <= 0.0 || c.y >= 1.0 || c.z >= 1.0) return 1.0;
  float sum = 0.0;
  for (int i = 0; i < 4; i++) {
    vec2 o = vec2(float(i & 1), float(i >> 1)) - 0.5;
    sum += texture(u_shadow, vec3(c.xy + o / 1024.0, c.z - 0.0005));
  }
  return sum / 4.0;
}

void main() {
  float d = texture(u_depth, v_uv).r;
  vec4 wp = u_inv_viewproj * vec4(v_uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
  vec3 p = wp.xyz / wp.w;
  vec3 view = normalize(p - u_cam);
  if (d >= 1.0) { o_color = vec4(sky(view), 1.0); return; }

  vec4 a = texture(u_albedo, v_uv);
  vec4 nr = texture(u_normal, v_uv);
  vec3 albedo = pow(a.rgb, vec3(2.2));
  vec3 n = normalize(nr.xyz * 2.0 - 1.0);
  float rough = max(nr.a, 0.05);
  float ao = a.a * texture(u_ssao, v_uv).r;

  float sh = shadow_at(p, n);
  float ndl = max(dot(n, u_sun_dir), 0.0);
  vec3 h = normalize(u_sun_dir - view);
  float spec = pow(max(dot(n, h), 0.0), mix(96.0, 4.0, rough)) * (1.0 - rough) * 0.6;
  vec3 light = u_sun_col * ndl * sh;
  vec3 specular = u_sun_col * spec * sh;
  vec3 ambient = mix(u_ground, u_sky, n.y * 0.5 + 0.5) * ao;

  for (int i = 0; i < 32; i++) {
    if (i >= u_nlights) break;
    vec3 l = u_lpos[i].xyz - p;
    float dist = length(l);
    float fall = clamp(1.0 - pow(dist / u_lpos[i].w, 4.0), 0.0, 1.0);
    float att = fall * fall / (dist * dist + 1.0);
    vec3 ld = l / max(dist, 0.001);
    light += u_lcol[i].rgb * max(dot(n, ld), 0.0) * att;
    specular += u_lcol[i].rgb * pow(max(dot(n, normalize(ld - view)), 0.0), mix(96.0, 4.0, rough)) * (1.0 - rough) * att * 0.5;
  }

  vec3 emissive = texture(u_emissive, v_uv).rgb * 8.0;
  o_color = vec4(albedo * (light + ambient) + specular + pow(emissive, vec3(2.2)), 1.0);
}
