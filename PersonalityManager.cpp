#include "NexusConfig.h"
#include "PersonalityManager.h"

static const char* const kExprNames[] = {
  "HAPPY", "CALM", "PLAYFUL", "SLEEPY", "SURPRISED", "SAD", "ANGRY", "THINKING"
};
static const char* const kMoodNames[] = {
  "CALM", "HAPPY", "PLAYFUL", "SLEEPY"
};
static const char* const kPresetNames[] = {
  "NORMAL", "CAT", "TIGER", "PANDA", "CUSTOM", "TIME"
};
static const ExpressionId kMoodBaseline[] = {
  EXPR_CALM, EXPR_HAPPY, EXPR_PLAYFUL, EXPR_SLEEPY
};
static const ExpressionId kPresetDefaults[] = {
  EXPR_CALM,     // NORMAL
  EXPR_PLAYFUL,  // CAT
  EXPR_ANGRY,    // TIGER (bold/fierce default)
  EXPR_SLEEPY,   // PANDA
  EXPR_HAPPY,    // CUSTOM
  EXPR_CALM      // TIME (no face drawn)
};

const char* PersonalityManager::name(ExpressionId face) {
  return (face < EXPRESSION_COUNT) ? kExprNames[face] : "CALM";
}

const char* PersonalityManager::personalityName(PersonalityId p) {
  return (p < PERSONALITY_COUNT) ? kMoodNames[p] : "CALM";
}

const char* PersonalityManager::presetName(FacePresetId p) {
  return (p < PRESET_COUNT) ? kPresetNames[p] : "NORMAL";
}

ExpressionId PersonalityManager::presetDefaultExpression(FacePresetId p) {
  return (p < PRESET_COUNT) ? kPresetDefaults[p] : EXPR_CALM;
}

void PersonalityManager::automatic(NexusState& s) {
  s.expressionAuto = true;
  reactionMs_ = 0;
  lastBehavior_ = millis();
  // Use preset's configured default expression, blended with mood baseline
  s.expression = s.defaultExpression;
  s.expressionReason = "Preset baseline";
  s.dirty = true;
}

void PersonalityManager::react(ExpressionId face, const char* reason, uint32_t duration) {
  reaction_ = face;
  reason_ = reason;
  reactionAt_ = millis();
  reactionMs_ = duration;
}

void PersonalityManager::nextExpression(NexusState& s) {
  ExpressionId next = static_cast<ExpressionId>((s.expression + 1) % EXPRESSION_COUNT);
  s.expression = next;
  s.defaultExpression = next;
  s.expressionAuto = true;
  s.expressionReason = "Tap cycle";
  s.dirty = true;
}

void PersonalityManager::previousExpression(NexusState& s) {
  ExpressionId prev = static_cast<ExpressionId>((s.expression + EXPRESSION_COUNT - 1) % EXPRESSION_COUNT);
  s.expression = prev;
  s.defaultExpression = prev;
  s.dirty = true;
}

bool PersonalityManager::setByName(NexusState& s, const String& exprName) {
  for (uint8_t i = 0; i < EXPRESSION_COUNT; i++) {
    if (exprName.equalsIgnoreCase(kExprNames[i])) {
      s.expression = static_cast<ExpressionId>(i);
      s.defaultExpression = s.expression;
      s.expressionAuto = false;
      s.expressionReason = "Manual hold";
      s.dirty = true;
      return true;
    }
  }
  return false;
}

void PersonalityManager::setPersonalityId(NexusState& s, PersonalityId id) {
  if (id >= PERSONALITY_COUNT) return;
  s.personality = id;
  s.defaultExpression = kMoodBaseline[id];
  if (s.expressionAuto) automatic(s);
  s.dirty = true;
}

void PersonalityManager::setPersonality(NexusState& s, const String& moodName) {
  for (uint8_t i = 0; i < PERSONALITY_COUNT; i++) {
    if (moodName.equalsIgnoreCase(kMoodNames[i])) {
      setPersonalityId(s, static_cast<PersonalityId>(i));
      return;
    }
  }
}

void PersonalityManager::setPresetId(NexusState& s, FacePresetId preset, ExpressionId defExpr) {
  if (preset >= PRESET_COUNT) return;
  s.activePreset = preset;
  s.defaultExpression = (defExpr < EXPRESSION_COUNT) ? defExpr : kPresetDefaults[preset];
  s.expression = s.defaultExpression;
  s.expressionAuto = true;
  s.dirty = true;
}

bool PersonalityManager::setPreset(NexusState& s, const String& pName, const String& defaultExprName) {
  for (uint8_t i = 0; i < PRESET_COUNT; i++) {
    if (pName.equalsIgnoreCase(kPresetNames[i])) {
      FacePresetId pid = static_cast<FacePresetId>(i);
      ExpressionId defEx = kPresetDefaults[pid];
      if (defaultExprName.length() > 0) {
        for (uint8_t e = 0; e < EXPRESSION_COUNT; e++) {
          if (defaultExprName.equalsIgnoreCase(kExprNames[e])) {
            defEx = static_cast<ExpressionId>(e);
            break;
          }
        }
      }
      setPresetId(s, pid, defEx);
      return true;
    }
  }
  return false;
}

void PersonalityManager::update(NexusState& s, uint32_t now) {
  if (s.activePreset == PRESET_TIME || s.activePreset == PRESET_CUSTOM) return;
  if (!s.expressionAuto) return;

  if (reactionMs_ > 0) {
    if (now - reactionAt_ < reactionMs_) {
      if (s.expression != reaction_) {
        s.expression = reaction_;
        s.expressionReason = reason_;
        s.dirty = true;
      }
      return;
    }
    automatic(s);
    return;
  }

  uint32_t idleInterval = s.settings.reactionHigh ? 12000 : 22000;
  if (now - lastBehavior_ >= idleInterval) {
    static const ExpressionId idlePool[][3] = {
      {EXPR_THINKING, EXPR_CALM, EXPR_SLEEPY},
      {EXPR_PLAYFUL, EXPR_HAPPY, EXPR_THINKING},
      {EXPR_SURPRISED, EXPR_HAPPY, EXPR_PLAYFUL},
      {EXPR_SLEEPY, EXPR_CALM, EXPR_THINKING}
    };
    ExpressionId pick = idlePool[s.personality][random(3)];
    react(pick, "Idle variation", 2800);
    s.expression = pick;
    s.dirty = true;
  }
}
