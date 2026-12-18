// 2D overlay quads in window pixels, top-left origin: solid rectangles and font glyphs.
layout(location = 0) in vec4 a_rect;   // x, y, w, h
layout(location = 1) in vec4 a_glyph;  // x: glyph code, or -1 for a solid rectangle
layout(location = 2) in vec4 a_color;
uniform vec2 u_screen;
out vec2 v_uv;
out float v_glyph;
out vec4 v_color;
void main() {
  vec2 q[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(0, 1), vec2(1, 0), vec2(1, 1));
  vec2 c = q[gl_VertexID];
  vec2 p = a_rect.xy + c * a_rect.zw;
  v_uv = c;
  v_glyph = a_glyph.x;
  v_color = a_color;
  gl_Position = vec4(p.x / u_screen.x * 2.0 - 1.0, 1.0 - p.y / u_screen.y * 2.0, 0.0, 1.0);
}
