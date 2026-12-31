// The panels drawn over the picture: Direct2D on the same graphics card. Immediate style: every widget is described anew each frame,
// draws itself and answers whether it was used.
#pragma once
#include "gpu.h"
#include <d2d1_3.h>
#include <d3d11on12.h>
#include <dwrite_3.h>
#include <map>
typedef u32 Col; // 0xRRGGBBAA
enum : Col { C_TEXT = 0xE9ECF0FF, C_DIM = 0x9CA5B1FF, C_FAINT = 0x6B7480FF, C_ACC = 0xFFB347FF, C_BLUE = 0x5FA8FFFF, C_GREEN = 0x5BD08AFF, C_RED = 0xFF5A4FFF, C_AMBER = 0xFFB02EFF, C_PANEL = 0x0D1116E0, C_CARD = 0x1A2028FF, C_BTN = 0x28303BFF, C_BTNH = 0x36404DFF, C_LINE = 0xFFFFFF14 };
struct UiIn { float x = -1, y = -1, wheel = 0; bool down = false, pressed = false, released = false; };
struct Box { float x = 0, y = 0, w = 0, h = 0; bool has(float a, float b) const { return a >= x && b >= y && a < x + w && b < y + h; } };
struct Ui {
  void init(Gpu& g); void resize(u32 w, u32 h); void begin(const UiIn& in, float scale); void end(); // end: hands the finished layer to the graphics queue
  Tex layer; UiIn in; float s = 1; u32 W = 0, H = 0; bool over = false; int active = 0; std::string tip;   // over: the mouse is on a panel
  void fill(Box b, Col c, float r = 0); void frame(Box b, Col c, float r = 0, float t = 1); void line(float x0, float y0, float x1, float y1, Col c, float t = 1); void circle(float x, float y, float r, Col c, float t = 0); void arc(float x, float y, float r, float a0, float a1, Col c, float t); void poly(const std::vector<v2>& p, Col c, float t, bool closed = false, Col inside = 0);
  float text(const std::string& t, float x, float y, float w, float size = 13, Col c = C_TEXT, int weight = 400, int align = 0, bool wrap = false, bool mono = false); // returns the height used; align 0 left 1 middle 2 right
  float width(const std::string& t, float size, int weight = 400); void clip(Box b); void unclip();
  bool hover(Box b) { bool h = b.has(in.x, in.y) && (!clips.size() || clips.back().has(in.x, in.y)); if (h) over = true; return h; }
  bool button(Box b, const std::string& t, bool on = false, Col accent = C_ACC, float size = 13, bool dead = false); bool toggle(Box b, const std::string& t, bool& v, Col accent = C_ACC); bool slider(int id, Box b, float& v, float lo, float hi, Col accent = C_ACC, float mark = -1e9f); void panel(Box b) { fill(b, C_PANEL, 10); frame(b, C_LINE, 10); block(b); } void block(Box b) { blocks.push_back(b); if (b.has(in.x, in.y)) over = true; } std::vector<Box> blocks, before; bool covered() const { for (auto& b : before) if (b.has(in.x, in.y)) return true; return false; } // covered: a panel lay under the mouse a frame ago
private: Gpu* g = nullptr; ComPtr<ID3D11Device> d11; ComPtr<ID3D11DeviceContext> c11; ComPtr<ID3D11On12Device> on12; ComPtr<ID2D1Factory3> d2; ComPtr<ID2D1Device2> dev; ComPtr<ID2D1DeviceContext2> dc; ComPtr<IDWriteFactory> dw; ComPtr<ID3D11Resource> wrap11; ComPtr<ID2D1Bitmap1> bmp; ComPtr<ID2D1SolidColorBrush> br; std::map<u32, ComPtr<IDWriteTextFormat>> fonts; std::vector<Box> clips; u32 slot = 0; std::map<std::string, ComPtr<IDWriteTextLayout>> cache;
  IDWriteTextFormat* font(float size, int weight, bool mono); ID2D1SolidColorBrush* col(Col c); IDWriteTextLayout* layout(const std::string& t, float w, float size, int weight, bool wrap, bool mono);
};
