    .ifndef GUARD_MACROS_ANIM_INC
    .set GUARD_MACROS_ANIM_INC, 1

    @ AnimCmd (include/animation.h) を書くためのマクロ
    @ idx はスプライトではメタスプライトの番号, パレットアニメーションでは PlttAnimData の番号

    @ idx を duration フレームのあいだ表示する
    @ e.g. ac_frame idx=0, duration=4
    .macro ac_frame idx:req, duration:req
        .byte \idx, \duration
    .endm

    @ idx 番目の AnimCmd に戻る (AC_GOTO)
    .macro ac_goto idx:req
        .byte \idx, 254
    .endm

    @ アニメーションの終わり (AC_TERMINATOR)
    .macro ac_end
        .byte 0, 255
    .endm

    @ アニメーション (AnimCmd の列) へのポインタの表を始める
    .macro animations label:req
        .balign 4, 0
        .global \label
        \label\():
    .endm

    .endif
