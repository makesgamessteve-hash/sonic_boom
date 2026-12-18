// Solid color, or the glyph's pixel from the 1024x8 font atlas (glyph n at x = 8n).
in vec2 v_uv;
in float v_glyph;
in vec4 v_color;
uniform sampler2D u_font;
out vec4 o_color;
void main() {
  float a = 1.0;
  if (v_glyph >= 0.0) {
    ivec2 t = ivec2(int(v_glyph) * 8 + min(int(v_uv.x * 8.0), 7), min(int(v_uv.y * 8.0), 7));
    a = texelFetch(u_font, t, 0).r;
  }
  if (a < 0.5) discard;
  o_color = v_color;
}
