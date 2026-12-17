// Water surface: analytic waves, Fresnel sky reflection with a shadowed sun glint, light absorbed
// with depth (clear in the shallows, deep color far down), and foam at the shore.
// Premultiplied output, blended with glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA).
in vec3 v_world;
uniform sampler2D u_depth;      // scene depth without water
uniform sampler2DShadow u_shadow;
uniform mat4 u_inv_viewproj;
uniform mat4 u_shadow_vp;
uniform vec3 u_cam;
uniform vec3 u_sun_dir;
uniform vec3 u_sun_col;
uniform vec3 u_sky;
uniform vec4 u_fog;
uniform vec4 u_water;           // rgb deep color, a clarity in metres
uniform vec2 u_low;
uniform float u_time;
out vec4 o_color;

vec3 wave_normal(vec2 p) {
  // (direction.xy, frequency, amplitude); deep-water speed is sqrt(g * k)
  vec4 w[4] = vec4[4](vec4(1.0, 0.3, 0.7, 0.06), vec4(-0.4, 1.0, 1.1, 0.04), vec4(0.7, -0.8, 2.3, 0.02), vec4(-0.9, -0.2, 3.7, 0.012));
  vec2 grad = vec2(0.0);
  for (int i = 0; i < 4; i++) {
    vec2 d = normalize(w[i].xy);
    float ph = dot(d, p) * w[i].z + u_time * sqrt(9.8 * w[i].z);
    grad += d * w[i].z * w[i].w * cos(ph);
  }
  return normalize(vec3(-grad.x, 1.0, -grad.y));
}

float shadow_at(vec3 p) {
  vec4 s = u_shadow_vp * vec4(p, 1.0);
  vec3 c = s.xyz / s.w * 0.5 + 0.5;
  if (c.x <= 0.0 || c.x >= 1.0 || c.y <= 0.0 || c.y >= 1.0 || c.z >= 1.0) return 1.0;
  return texture(u_shadow, c);
}

void main() {
  vec3 view = normalize(v_world - u_cam);
  vec3 n = wave_normal(v_world.xz);
  if (view.y > 0.0) n = vec3(0.0, -1.0, 0.0); // seen from below
  float fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, -view), 0.0), 5.0);
  vec3 r = reflect(view, n);
  float sh = shadow_at(v_world);
  vec3 refl = mix(u_fog.rgb * (u_sky + u_sun_col * 0.15), u_sky, smoothstep(-0.05, 0.45, abs(r.y)));
  refl += u_sun_col * pow(max(dot(r, u_sun_dir), 0.0), 300.0) * 40.0 * sh;

  vec2 uv = gl_FragCoord.xy / u_low;
  float d = texture(u_depth, uv).r;
  vec4 sp = u_inv_viewproj * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
  float thick = d >= 1.0 ? 1000.0 : length(sp.xyz / sp.w - v_world);
  float trans = exp(-thick / max(u_water.a, 0.01));
  vec3 lit = u_sun_col * max(u_sun_dir.y, 0.0) * (0.3 + 0.7 * sh) + u_sky;
  vec3 deep = u_water.rgb * lit * 0.4;
  float foam = smoothstep(0.3, 0.0, thick) * (0.6 + 0.4 * sin(v_world.x * 3.0 + v_world.z * 2.0 + u_time * 2.0));
  vec3 color = fres * refl + (1.0 - fres) * (1.0 - trans) * deep;
  float alpha = 1.0 - trans * (1.0 - fres);
  color = mix(color, lit * 0.8, foam);
  o_color = vec4(color, max(alpha, foam));
}
