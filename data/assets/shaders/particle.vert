// Camera-facing particle quads, one instance per particle. Smoke is lit per particle by the sun
// (with shadows), sky and point lights; fire and sparks glow. Distance fog is applied here too.
layout(location = 0) in vec4 a_pos_size;
layout(location = 1) in vec4 a_color;  // linear rgb, opacity
layout(location = 2) in vec4 a_extra;  // emissive, seed, age 0..1
uniform mat4 u_viewproj;
uniform mat4 u_shadow_vp;
uniform sampler2DShadow u_shadow;
uniform vec3 u_cam;
uniform vec3 u_cam_right;
uniform vec3 u_cam_up;
uniform vec3 u_sun_dir;
uniform vec3 u_sun_col;
uniform vec3 u_sky;
uniform vec3 u_ground;
uniform vec4 u_fog;
uniform float u_fog_height;
uniform int u_nlights;
uniform vec4 u_lpos[32];
uniform vec4 u_lcol[32];
out vec2 v_q;
out vec4 v_color;
out float v_seed;

void main() {
  vec2 q[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(-1, 1), vec2(-1, 1), vec2(1, -1), vec2(1, 1));
  vec2 c = q[gl_VertexID];
  vec3 p = a_pos_size.xyz;
  vec3 light = vec3(a_extra.x);
  if (a_extra.x <= 0.0) {
    vec4 s = u_shadow_vp * vec4(p, 1.0);
    vec3 sc = s.xyz / s.w * 0.5 + 0.5;
    float sh = (sc.x <= 0.0 || sc.x >= 1.0 || sc.y <= 0.0 || sc.y >= 1.0 || sc.z >= 1.0) ? 1.0 : texture(u_shadow, sc);
    light = u_sun_col * sh * 0.6 + mix(u_ground, u_sky, 0.7);
    for (int i = 0; i < 32; i++) {
      if (i >= u_nlights) break;
      vec3 l = u_lpos[i].xyz - p;
      float r2 = dot(l, l), rad2 = u_lpos[i].w * u_lpos[i].w;
      if (r2 < rad2) light += u_lcol[i].rgb * (1.0 - r2 / rad2) / (r2 + 1.0);
    }
  }
  float dist = length(p - u_cam);
  float fog = exp(-u_fog.a * dist * exp(-max(p.y, 0.0) * u_fog_height));
  // premultiplied: glowing particles add light (alpha 0), smoke covers what is behind it
  v_color = vec4(a_color.rgb * light * a_color.a * fog, a_extra.x > 0.0 ? 0.0 : a_color.a);
  v_q = c;
  v_seed = a_extra.y;
  gl_Position = u_viewproj * vec4(p + (u_cam_right * c.x + u_cam_up * c.y) * a_pos_size.w * 0.5, 1.0);
}
