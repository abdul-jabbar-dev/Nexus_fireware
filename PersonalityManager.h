#pragma once
#include <Arduino.h>
#include "NexusState.h"

class PersonalityManager {
public:
  void update(NexusState& state, uint32_t now);
  void nextExpression(NexusState& state);
  void previousExpression(NexusState& state);
  bool setByName(NexusState& state, const String& name);
  void setPersonality(NexusState& state, const String& name);
  void setPersonalityId(NexusState& state, PersonalityId id);
  bool setPreset(NexusState& state, const String& presetName, const String& defaultExprName = "");
  void setPresetId(NexusState& state, FacePresetId preset, ExpressionId defExpr);
  void automatic(NexusState& s);
  void react(ExpressionId face, const char* reason, uint32_t duration);

  static const char* name(ExpressionId face);
  static const char* personalityName(PersonalityId p);
  static const char* presetName(FacePresetId p);
  static ExpressionId presetDefaultExpression(FacePresetId p);

private:
  uint32_t reactionAt_ = 0;
  uint32_t reactionMs_ = 0;
  ExpressionId reaction_ = EXPR_CALM;
  const char* reason_ = "";
  uint32_t lastBehavior_ = 0;
};
