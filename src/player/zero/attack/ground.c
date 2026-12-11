#include "global.h"
#include "motion.h"
#include "player.h"
#include "player/zero_mode.h"
#include "sound.h"
#include "weapon.h"

void Zero_UpdateIdleAttack(Player* z);
void Zero_UpdateWalkAttack(Player* z);
void Zero_UpdateDashAttack(Player* z);

void Zero_UpdateGroundAttack(Player* z) {
  static const PlayerFunc gZeroMode0Actions3[] = {
      [GROUND_IDLE] = Zero_UpdateIdleAttack,
      [GROUND_WALK] = Zero_UpdateWalkAttack,
      [GROUND_DASH] = Zero_UpdateDashAttack,
  };
  (gZeroMode0Actions3[z->mode[2]])(z);
}
