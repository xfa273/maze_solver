// 通常旋回用動作配列 - HM_Nightfall-mini形式 - 生成日時: Oct 22 2025
// 動作数: 61

// フォーマット:
// 200+: 直進（値は 200 + ステップ数）半区画単位
// 300: 右小回り
// 400: 左小回り
// 500: 右大回り
// 600: 左大回り
// 700+: 45°ターン 701:右入り 702:左入り 703:右出 704:左出
// 800+: V90ターン 801:右 802:左
// 900+: 135°ターン 901:右入り 902:左入り 903:右出 904:左出
// 1000+: 斜め直進

const uint16_t normal_turn_motion_count = 61;
const uint16_t normal_turn_motions[] = {
    202, 300, 400, 400, 300, 224, 300, 228, 300, 204, 
    300, 300, 400, 300, 400, 222, 400, 214, 400, 400, 
    212, 300, 300, 208, 400, 400, 208, 300, 300, 400, 
    300, 400, 300, 400, 300, 400, 300, 400, 300, 400, 
    300, 400, 300, 400, 300, 202, 300, 400, 300, 202, 
    300, 400, 300, 400, 300, 400, 300, 400, 300, 300, 
    204
};

/* 動作配列の説明:
   S1 -> R -> L -> L -> R -> S12 -> R -> S14 -> R -> S2 -> 
   R -> R -> L -> R -> L -> S11 -> L -> S7 -> L -> L -> 
   S6 -> R -> R -> S4 -> L -> L -> S4 -> R -> R -> L -> 
   R -> L -> R -> L -> R -> L -> R -> L -> R -> L -> 
   R -> L -> R -> L -> R -> S1 -> R -> L -> R -> S1 -> 
   R -> L -> R -> L -> R -> L -> R -> L -> R -> R -> 
   S2

   詳細表示:
   STRAIGHT_1 -> TURN_R -> TURN_L -> TURN_L -> TURN_R -> 
   STRAIGHT_12 -> TURN_R -> STRAIGHT_14 -> TURN_R -> STRAIGHT_2 -> 
   TURN_R -> TURN_R -> TURN_L -> TURN_R -> TURN_L -> 
   STRAIGHT_11 -> TURN_L -> STRAIGHT_7 -> TURN_L -> TURN_L -> 
   STRAIGHT_6 -> TURN_R -> TURN_R -> STRAIGHT_4 -> TURN_L -> 
   TURN_L -> STRAIGHT_4 -> TURN_R -> TURN_R -> TURN_L -> 
   TURN_R -> TURN_L -> TURN_R -> TURN_L -> TURN_R -> 
   TURN_L -> TURN_R -> TURN_L -> TURN_R -> TURN_L -> 
   TURN_R -> TURN_L -> TURN_R -> TURN_L -> TURN_R -> 
   STRAIGHT_1 -> TURN_R -> TURN_L -> TURN_R -> STRAIGHT_1 -> 
   TURN_R -> TURN_L -> TURN_R -> TURN_L -> TURN_R -> 
   TURN_L -> TURN_R -> TURN_L -> TURN_R -> TURN_R -> 
   STRAIGHT_2
*/
