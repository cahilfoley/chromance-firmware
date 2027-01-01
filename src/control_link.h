#pragma once

#include <chromance/show.h>

/// How Home Assistant and the controller talk. They are separate tasks on core 0, because connecting to a broker that is
/// down can take many seconds, and the button, the clock and the automatic cycle can't wait for that.
///
/// Only the controller touches the Show. Home Assistant sends it commands, and reads back what came of them.
namespace control_link {

struct Command {
  enum class Type : uint8_t { Power, Brightness, Cycle, Party, Choose, Perform, Music };
  Type type;
  uint8_t value;  ///< On or off, a brightness, or an AnimationId.
};

/// What Home Assistant shows. Fits in one 32-bit atomic, like a Scene.
struct Status {
  chromance::AnimationId animation;
  uint8_t brightness;
  bool enabled;
  bool cycle;
  bool party;
  bool music;
};

/// Call before the other functions.
void begin();

/// Home Assistant: pass on a command. Never waits. Returns false if the controller is so far behind that it got lost.
bool send(Command command);
Status read();

/// Controller: the next command, if there is one.
bool receive(Command& command);
void publish(const chromance::Show& show);

}  // namespace control_link
