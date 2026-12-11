#ifndef __INCLUDE_PLAYER_ZERO_MODE_H__
#define __INCLUDE_PLAYER_ZERO_MODE_H__

// ゼロの Player.mode[1]
enum ZeroMode {
  ZERO_GROUND = 0,     // 地上(棒立ち、歩き、ダッシュ、Zセイバー、etc...)
  ZERO_AIR = 1,        // 空中
  ZERO_WALL = 2,       // 壁ずり
  ZERO_LADDER = 3,     // はしご
  ZERO_DAMAGED = 4,    // 被ダメ
  ZERO_DOOR_2D = 5,    // ドア(2D, ボス部屋とか)
  ZERO_DOOR_3D = 6,    // ドア(3D, ベースのドアとか)
  ZERO_BINDED = 7,     // (レバガチャが必要な)拘束状態
  ZERO_FLOAT = 8,      // floated by Birleaf or Biraid
  ZERO_TALK = 9,       // 仁王立ち(会話時)
  ZERO_TELEPORT = 10,  // 転送
  ZERO_CYBER = 11,     // サイバー空間のドア
};

// ZERO_GROUND のときの mode[2]
enum ZeroGround {
  GROUND_IDLE = 0,
  GROUND_WALK = 1,
  GROUND_DASH = 2,
};

// GROUND_IDLE のときの mode[3] (名前は仮)
enum ZeroIdle {
  IDLE_STEP_0 = 0,
  IDLE_STEP_1 = 1,
};

// GROUND_WALK のときの mode[3] (名前は仮)
enum ZeroWalk {
  WALK_STEP_0 = 0,
  WALK_STEP_1 = 1,
  WALK_STEP_2 = 2,
};

// GROUND_DASH のときの mode[3] (名前は仮)
enum ZeroDash {
  DASH_STEP_0 = 0,
  DASH_STEP_1 = 1,
};

// Entity.mode[2], see Zero_UpdateAir
enum ZeroAir {
  AIR_JUMP = 0,  // 踏み切り, mode[3] はジャンプの種類 (enum ZeroJumpKind)
  AIR_RISE = 1,  // 上昇中, mode[3] はジャンプの種類のまま
  AIR_FALL = 2,  // 落下中, mode[3] は段階
};

// ジャンプの種類 (used in Zero_StartJump, Zero_JumpRise)
enum ZeroJumpKind {
  NORMAL_JUMP = 0,
  DOUBLE_JUMP = 1,
  WALL_JUMP = 2,
  ROD_JUMP = 3,            // リコイルロッドで跳ね上がる
  SPLIT_HEAVENS_JUMP = 4,  // 龍炎刃
};

// AIR_FALL のときの mode[3] (名前は仮)
enum ZeroJumpFall {
  JUMP_FALL_STEP_0 = 0,
  JUMP_FALL_STEP_1 = 1,
  JUMP_FALL_STEP_2 = 2,
};

// ZERO_WALL のときの mode[2]
enum ZeroWall {
  WALL_START = 0,  // 壁に張り付いた最初のフレーム
  WALL_SLIDE = 1,  // 壁ずり中
};

// ZERO_LADDER のときの mode[2]
enum ZeroLadder {
  LADDER_UP = 0,
  LADDER_DOWN = 1,
};

// LADDER_UP のときの mode[3] (名前は仮)
enum ZeroLadderUp {
  LADDER_UP_STEP_0 = 0,
  LADDER_UP_STEP_1 = 1,
  LADDER_UP_STEP_2 = 2,
};

// LADDER_DOWN のときの mode[3] (名前は仮)
enum ZeroLadderDown {
  LADDER_DOWN_STEP_0 = 0,
  LADDER_DOWN_STEP_1 = 1,
  LADDER_DOWN_STEP_2 = 2,
  LADDER_DOWN_STEP_3 = 3,
};

// ZERO_DAMAGED のときの mode[2]
enum ZeroDamaged {
  DAMAGED_START = 0,   // 被ダメの最初のフレーム, 死んでいれば DAMAGED_KILLED, そうでなければ DAMAGED_STUN
  DAMAGED_STUN = 1,    // のけぞり, mode[3] は enum ZeroStun
  DAMAGED_KILLED = 2,  // 死亡, mode[3] は enum ZeroDeath
};

// DAMAGED_STUN のときの mode[3]
enum ZeroStun {
  STUN_START = 0,
  STUN_KNOCKBACK = 1,      // 地上でのけぞる
  STUN_AIR_KNOCKBACK = 2,  // 空中でのけぞる
};

// DAMAGED_KILLED のときの mode[3]
enum ZeroDeath {
  DEATH_START = 0,
  DEATH_VANISH = 1,
  DEATH_EXPLODE = 2,
  DEATH_DEAD = 3,
};

// ZERO_DOOR_2D のときの mode[2]
enum ZeroDoor2D {
  DOOR_2D_START = 0,
  DOOR_2D_WAIT = 1,  // エリアの切り替えが終わるのを待つ
};

// ZERO_DOOR_3D のときの mode[2]
enum ZeroDoor3D {
  DOOR_3D_START = 0,
  DOOR_3D_WALK_TO = 1,  // door3d_x まで歩く, DOOR_3D_START は DOOR_3D_INSIDE に進むので使われていないかもしれない
  DOOR_3D_INSIDE = 2,   // ドアに入っている間
};

// ZERO_BINDED のときの mode[2]
enum ZeroBinded {
  BINDED_START = 0,      // 拘束された最初のフレーム, 足場があるかで次を決める
  BINDED_ON_GROUND = 1,  // 地上で拘束されている
  BINDED_IN_AIR = 2,     // 空中で拘束されている (落ちて着地すると BINDED_ON_GROUND)
};

// ZERO_FLOAT のときの mode[2] (名前は仮)
enum ZeroFloat {
  FLOAT_STEP_0 = 0,
  FLOAT_STEP_1 = 1,
  FLOAT_STEP_2 = 2,
};

// ZERO_TALK のときの mode[2] (名前は仮)
enum ZeroTalk {
  TALK_STEP_0 = 0,
  TALK_STEP_1 = 1,
};

// ZERO_TELEPORT のときの mode[2] (名前は仮)
enum ZeroTeleport {
  TELEPORT_STEP_0 = 0,
  TELEPORT_STEP_1 = 1,
  TELEPORT_STEP_2 = 2,
  TELEPORT_STEP_3 = 3,
  TELEPORT_STEP_4 = 4,
};

// ZERO_CYBER のときの mode[2] (名前は仮)
enum ZeroCyberDoor {
  CYBER_DOOR_STEP_0 = 0,
  CYBER_DOOR_STEP_1 = 1,
  CYBER_DOOR_STEP_2 = 2,
};

#endif  // __INCLUDE_PLAYER_ZERO_MODE_H__
