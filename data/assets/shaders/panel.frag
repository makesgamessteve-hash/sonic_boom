// The overlay texture holds premultiplied colour; the panel is blended with (ONE, ONE_MINUS_SRC_ALPHA).
uniform sampler2D u_panel;
in vec2 v_uv;
out vec4 o_color;
void main() {
  o_color = texture(u_panel, v_uv);
}
