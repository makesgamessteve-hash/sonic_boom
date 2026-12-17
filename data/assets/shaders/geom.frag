// Writes the G-buffer: albedo + vertex AO, normal + roughness, emissive (scaled by 1/8).
in vec3 v_nrm;
in vec4 v_col;
in vec2 v_mat;
uniform vec4 u_tint; // rgb multiplies albedo, a adds emissive strength
layout(location = 0) out vec4 o_albedo;
layout(location = 1) out vec4 o_normal;
layout(location = 2) out vec4 o_emissive;
void main() {
  vec3 albedo = v_col.rgb * u_tint.rgb;
  o_albedo = vec4(albedo, v_col.a);
  o_normal = vec4(normalize(v_nrm) * 0.5 + 0.5, v_mat.y);
  float strength = min(v_mat.x * 4.0 + u_tint.a, 8.0);
  o_emissive = vec4(albedo * strength / 8.0, 1.0);
}
