// A large flat water plane that follows the camera; waves are added per pixel in water.frag.
uniform mat4 u_viewproj;
uniform vec3 u_cam;
uniform float u_level;
out vec3 v_world;
void main() {
  vec2 q[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(-1, 1), vec2(-1, 1), vec2(1, -1), vec2(1, 1));
  v_world = vec3(u_cam.x + q[gl_VertexID].x * 300.0, u_level, u_cam.z + q[gl_VertexID].y * 300.0);
  gl_Position = u_viewproj * vec4(v_world, 1.0);
}
