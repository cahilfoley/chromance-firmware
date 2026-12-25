#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "chromance/color.h"
#include "chromance/frame.h"
#include "chromance/layout.h"

namespace chromance {

/// A straight dab of paint. A finger moving over a phone makes a chain of these.
struct Stroke {
  Point from;  ///< In strip lengths from the centre of the wall, like Layout.
  Point to;
  Color color;
  float radius = 0.3f;
};

/// What people have drawn on the wall. Paint covers whatever it is put over, and black is the eraser.
class Drawing {
 public:
  /// Whether paint fades after a while, 0 or 1, and then red, green and blue for each LED.
  static constexpr size_t kSavedBytes = 1 + 3 * kLedCount;
  using Saved = std::array<uint8_t, kSavedBytes>;

  void paint(const Layout& layout, const Stroke& stroke);
  void clear() { paint_.clear(); }
  void setFading(bool on) { fading_ = on; }

  /// Let paint fade, if that is on.
  void advance(float dt);

  const Color& operator[](int led) const { return paint_[led]; }

  void save(Saved& bytes) const;
  void load(const Saved& bytes);

 private:
  Frame paint_;
  bool fading_ = false;
};

/// One instruction from a drawing page.
struct DrawCommand {
  enum class Type : uint8_t {
    Paint = 1,
    Clear = 2,
    SetFading = 3,
    Finish = 4,  ///< Give the wall back to whatever it was showing.
  };

  Type type = Type::Clear;
  bool fading = false;
  Stroke stroke;
};

/// Read the next instruction from a message and move `position` past it. Returns false at the end, or if the rest makes no
/// sense. Each starts with its type:
///
///   1, red, green, blue, radius in 1/100 strips, then from x, from y, to x and to y in 1/1000 strips (int16, low byte
///      first)
///   2
///   3, on (0 or 1)
///   4
bool readCommand(const uint8_t* message, size_t size, size_t& position, DrawCommand& command);

}  // namespace chromance
