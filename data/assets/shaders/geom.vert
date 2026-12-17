// Scene geometry: voxels, boxes and meshes. Shared by the G-buffer and shadow passes.
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec4 a_nrm;
layout(location = 2) in vec4 a_col;
layout(location = 3) in vec4 a_mat;
uniform mat4 u_model;
uniform mat4 u_viewproj;
out vec3 v_nrm;
out vec4 v_col;
out vec2 v_mat;
void main() {
  vec4 world = u_model * vec4(a_pos, 1.0);
  v_nrm = mat3(u_model) * a_nrm.xyz;
  v_col = a_col;
  v_mat = a_mat.xy;
  gl_Position = u_viewproj * world;
}
