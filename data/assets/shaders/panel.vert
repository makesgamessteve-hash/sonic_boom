// XR: a flat panel in the world showing the 2D overlay; one unit square scaled by u_model.
uniform mat4 u_viewproj;
uniform mat4 u_model;
out vec2 v_uv;
void main() {
  vec2 q[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(0, 1), vec2(1, 0), vec2(1, 1));
  v_uv = q[gl_VertexID];
  gl_Position = u_viewproj * u_model * vec4(v_uv - 0.5, 0.0, 1.0);
}
