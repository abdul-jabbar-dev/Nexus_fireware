#include "PetReaction.h"

void PetReaction::touch(bool right, NexusPage page, PersonalityId mood, uint32_t now) {
  if (page != PAGE_FACE && page != PAGE_PERSONALIZE) return;
  streak_ = streak_ && page == page_ && now - started_ < 4500 ? min(8, streak_ + 1) : 1;
  started_ = now;
  page_ = page;
  right_ = right;
  running_ = true;
  // Preserve saved personality IDs: Calm=Shy, Happy=Cute, Playful, Sleepy.
  if (streak_ == 1) face_ = right ? Happy : (mood == PERSONALITY_SLEEPY ? Sleep : Blush);
  else if (streak_ >= 4) face_ = right ? (random(2) ? Play : Surprise) : (random(2) ? Love : Beg);
  else if (mood == PERSONALITY_SLEEPY) face_ = right ? Purr : Sleep;
  else if (mood == PERSONALITY_PLAYFUL) face_ = right ? Play : Beg;
  else if (mood == PERSONALITY_CALM) face_ = right ? Purr : Blush;
  else face_ = right ? Love : Purr;
}

bool PetReaction::active(NexusPage page, uint32_t now) {
  if (page != page_) { running_ = false; streak_ = 0; }
  if (now - started_ >= 2200) running_ = false;
  return running_;
}

static void heart(Adafruit_GFX& d, int x, int y, int r) {
  d.fillCircle(x-r, y, r, 1);
  d.fillCircle(x+r, y, r, 1);
  d.fillTriangle(x-2*r, y, x+2*r, y, x, y+3*r, 1);
}

void PetReaction::draw(Adafruit_GFX& d, uint32_t now) const {
  const uint32_t t = now - started_;
  const int f = t / 66;
  const Face face = face_ == Surprise && t > 600 ? Happy : face_;
  const int dx = (right_ ? 1 : -1) * (t < 330 ? 3 : 0) + (face == Purr ? f%3-1 : 0);
  const int y = 39 - (face == Play ? abs(f%10-5) : 0);
  for (int side = -1; side <= 1; side += 2) {
    const int x = 64 + side*23 + dx;
    if (face == Love) heart(d, x, y-3, 5);
    else if (face == Surprise || face == Beg || (face == Play && (side == 1 || f%14 > 6))) {
      d.fillRoundRect(x-9,y-12,19,24,8,1);
      d.fillCircle(x+3,y-5,face == Beg ? 5 : 3,0);
      if (face == Beg) d.fillCircle(x-4,y+5,2,0);
    } else if (face == Sleep || (face == Happy && t >= 400 && t < 540)) {
      d.drawLine(x-9,y,x,y+4,1); d.drawLine(x,y+4,x+9,y,1);
    } else {
      for (int i=0;i<2;++i) {
        d.drawLine(x-10,y+i,x,y-7+i,1); d.drawLine(x,y-7+i,x+10,y+i,1);
      }
    }
    if (face == Blush || face == Love) {
      for (int i=0;i<3;++i) d.drawLine(x+side*7+i*3,y+9,x+side*7+i*3-2,y+13,1);
    }
    if (face == Love || face == Blush || face == Play || face == Happy) {
      const int sx = 64+side*47, sy = 27 + (27-(f*2+(side+1)*5)%28);
      if (face == Love || face == Blush) heart(d,sx,sy,2);
      else { d.drawFastVLine(sx,sy-3,7,1); d.drawFastHLine(sx-3,sy,7,1); }
    }
  }
  if (face == Surprise || face == Beg) d.drawCircle(64+dx,y+12,3,1);
  else if (face == Sleep) d.drawFastHLine(61+dx,y+12,7,1);
  else { d.drawLine(58+dx,y+10,64+dx,y+14,1); d.drawLine(64+dx,y+14,70+dx,y+10,1); }
}
