#include "GestureMapper.h"
using A = GestureAction;
bool GestureMapper::bind(unsigned page, unsigned gesture, unsigned action) {
  if (page > PAGE_CONNECTIVITY || gesture >= GESTURE_COUNT || action >= unsigned(A::Count)) return false;
  bindings_[page][gesture] = action + 1;
  return true;
}
A GestureMapper::resolve(NexusPage page, TouchGesture g) const {
  if (page > PAGE_CONNECTIVITY || g >= GESTURE_COUNT || profile == Off) return A::None;
  if (profile == Custom && bindings_[page][g]) return A(bindings_[page][g] - 1);
  const bool advanced = profile == Advanced || profile == Custom;
  const bool backOnDouble = page == PAGE_MENU || page == PAGE_SETTINGS;
  const bool petPage = page == PAGE_FACE || page == PAGE_PERSONALIZE;
  switch (g) {
    case GESTURE_SINGLE: return A::Forward;
    case GESTURE_B_SHORT: return page == PAGE_FACE || page == PAGE_MENU ? A::Reverse : A::Back;
    case GESTURE_LONG: return A::Select;
    case GESTURE_B_LONG: return A::Back;
    case GESTURE_VERY_LONG: return page == PAGE_FACE ? A::Idle : A::Home;
    case GESTURE_B_VERY_LONG: return A::Home;
    case GESTURE_DOUBLE: return !advanced ? A::None : backOnDouble ? A::Back : A::Shortcut;
    case GESTURE_B_DOUBLE: return !advanced ? A::None : backOnDouble ? A::Back : page == PAGE_FACE ? A::Dismiss : page == PAGE_TIMER ? A::StopTimer : A::None;
    case GESTURE_AB: return advanced && petPage ? A::PetRight : A::None;
    case GESTURE_BA: return advanced && petPage ? A::PetLeft : A::None;
    case GESTURE_BOTH: return !advanced ? A::None : page == PAGE_FACE ? A::QuickSettings : A::Select;
    case GESTURE_BOTH_LONG: return A::Connectivity;
    default: return A::None;
  }
}
