/**
 * マイクロマウス迷路ソルバー（斜め優先版）
 * 直線と斜め移動を優先する経路探索アルゴリズム
 * ASCII文字版（互換性向上）
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <float.h>
#include <math.h>

// 設定ファイルをインクルード
#include "maze_config.h"

// 座標を表す構造体
typedef struct {
    int x;
    int y;
} Position;

// 方向タイプの定義
typedef enum {
    DIR_NORTH = 0,
    DIR_EAST  = 1, 
    DIR_SOUTH = 2,
    DIR_WEST  = 3,
    DIR_UNKNOWN = 4
} Direction;

// 機体動作の定義
typedef enum {
    MOTION_STRAIGHT = 0, // 直進
    MOTION_TURN_RIGHT = 1, // 右折
    MOTION_TURN_LEFT = 2, // 左折
    MOTION_TURN_AROUND = 3, // 旋回
    MOTION_STOP = 4, // 停止
    MOTION_UNKNOWN = 5, // 不明な動作
    MOTION_STRAIGHT_N = 6 // Nマス直進（値は MOTION_STRAIGHT_N + (N * 2)）
} MotionType;

// 方向を文字列で表現
static const char* direction_names[] = {
    "NORTH",
    "EAST",
    "SOUTH",
    "WEST",
    "UNKNOWN"
};

// 方向を短いシンボルで表現
static const char* direction_symbols[] = {
    "N",
    "E",
    "S",
    "W",
    "?"
};

// 機体動作の名前
static const char* motion_names[] = {
    "STRAIGHT",
    "TURN_RIGHT",
    "TURN_LEFT",
    "TURN_AROUND",
    "STOP",
    "UNKNOWN"
};

// 機体動作の短いシンボル
static const char* motion_symbols[] = {
    "S",
    "R",
    "L",
    "A",
    "X",
    "?"
};

// HM_Nightfall-miniの仕様に合わせた動作定義
#define HM_ACTION_STRAIGHT 200    // 直進
#define HM_ACTION_TURN_R    300    // 右小回り
#define HM_ACTION_TURN_L    400    // 左小回り
#define HM_ACTION_L_TURN_R  500    // 右大回り
#define HM_ACTION_L_TURN_L  600    // 左大回り
#define HM_ACTION_45DEG     700    // 45°ターン
#define HM_ACTION_V90       800    // V90ターン
#define HM_ACTION_135DEG    900    // 135°ターン
#define HM_ACTION_DIAG_ST   1000   // 斜め直進

// 動作配列の値をテキスト表現に変換する関数
const char* get_hm_action_name(int action_code) {
    static char buffer[32];
    
    int action_type = action_code / 100 * 100; // 上位1桁を取得
    int action_param = action_code % 100;     // 下位2桁を取得
    
    switch (action_type) {
        case HM_ACTION_STRAIGHT:
            if (action_param == 0) {
                sprintf(buffer, "STRAIGHT");
            } else {
                sprintf(buffer, "STRAIGHT_%d", action_param / 2);
            }
            break;
        case HM_ACTION_TURN_R:
            sprintf(buffer, "TURN_R");
            break;
        case HM_ACTION_TURN_L:
            sprintf(buffer, "TURN_L");
            break;
        case HM_ACTION_L_TURN_R:
            sprintf(buffer, "L_TURN_R");
            break;
        case HM_ACTION_L_TURN_L:
            sprintf(buffer, "L_TURN_L");
            break;
        case HM_ACTION_45DEG:
            switch (action_param) {
                case 1: sprintf(buffer, "45DEG_R_IN"); break;
                case 2: sprintf(buffer, "45DEG_L_IN"); break;
                case 3: sprintf(buffer, "45DEG_R_OUT"); break;
                case 4: sprintf(buffer, "45DEG_L_OUT"); break;
                default: sprintf(buffer, "45DEG_?"); break;
            }
            break;
        case HM_ACTION_V90:
            switch (action_param) {
                case 1: sprintf(buffer, "V90_R"); break;
                case 2: sprintf(buffer, "V90_L"); break;
                default: sprintf(buffer, "V90_?"); break;
            }
            break;
        case HM_ACTION_135DEG:
            switch (action_param) {
                case 1: sprintf(buffer, "135DEG_R_IN"); break;
                case 2: sprintf(buffer, "135DEG_L_IN"); break;
                case 3: sprintf(buffer, "135DEG_R_OUT"); break;
                case 4: sprintf(buffer, "135DEG_L_OUT"); break;
                default: sprintf(buffer, "135DEG_?"); break;
            }
            break;
        case HM_ACTION_DIAG_ST:
            sprintf(buffer, "DIAG_ST_%d", action_param);
            break;
        default:
            sprintf(buffer, "UNKNOWN_%d", action_code);
            break;
    }
    
    return buffer;
}

// 動作配列の値を短いシンボルに変換する関数
const char* get_hm_action_symbol(int action_code) {
    static char buffer[32];
    
    int action_type = action_code / 100 * 100; // 上位1桁を取得
    int action_param = action_code % 100;     // 下位2桁を取得
    
    switch (action_type) {
        case HM_ACTION_STRAIGHT:
            if (action_param == 0) {
                sprintf(buffer, "S");
            } else {
                sprintf(buffer, "S%d", action_param / 2);
            }
            break;
        case HM_ACTION_TURN_R:
            sprintf(buffer, "R");
            break;
        case HM_ACTION_TURN_L:
            sprintf(buffer, "L");
            break;
        case HM_ACTION_L_TURN_R:
            sprintf(buffer, "LR");
            break;
        case HM_ACTION_L_TURN_L:
            sprintf(buffer, "LL");
            break;
        case HM_ACTION_45DEG:
            switch (action_param) {
                case 1: sprintf(buffer, "45R-"); break;
                case 2: sprintf(buffer, "45L-"); break;
                case 3: sprintf(buffer, "-45R"); break;
                case 4: sprintf(buffer, "-45L"); break;
                default: sprintf(buffer, "45?"); break;
            }
            break;
        case HM_ACTION_V90:
            switch (action_param) {
                case 1: sprintf(buffer, "V90R"); break;
                case 2: sprintf(buffer, "V90L"); break;
                default: sprintf(buffer, "V90?"); break;
            }
            break;
        case HM_ACTION_135DEG:
            switch (action_param) {
                case 1: sprintf(buffer, "135R-"); break;
                case 2: sprintf(buffer, "135L-"); break;
                case 3: sprintf(buffer, "-135R"); break;
                case 4: sprintf(buffer, "-135L"); break;
                default: sprintf(buffer, "135?"); break;
            }
            break;
        case HM_ACTION_DIAG_ST:
            sprintf(buffer, "D%d", action_param);
            break;
        default:
            sprintf(buffer, "?%d", action_code);
            break;
    }
    
    return buffer;
}

// 内部の動作形式をHM_Nightfall-miniの動作形式に変換する関数
int convert_to_hm_action(MotionType motion) {
    if (motion >= MOTION_STRAIGHT_N) {
        // Nマス直進の場合
        int steps = (motion - MOTION_STRAIGHT_N) / 2 + 1;
        // 直進を半区画単位に変換（マス数を2倍に）
        return HM_ACTION_STRAIGHT + (steps * 2);
    }
    
    switch (motion) {
        case MOTION_STRAIGHT:
            return HM_ACTION_STRAIGHT + 2; // 1マス直進は2ステップ
        case MOTION_TURN_RIGHT:
            return HM_ACTION_TURN_R;      // 右小回り
        case MOTION_TURN_LEFT:
            return HM_ACTION_TURN_L;      // 左小回り
        case MOTION_TURN_AROUND:
            return HM_ACTION_V90 + 1;     // V90右旋回として処理
        case MOTION_STOP:
            return 0;                     // 停止（未定義）
        default:
            return 0;                     // 不明な動作
    }
}

// 通常旋回用の動作配列をHM_Nightfall-mini形式でファイルに保存する関数
void save_normal_turn_motions_to_file(MotionType* motions, int motion_length, const char* filename) {
    if (motions == NULL || motion_length <= 0) {
        printf("   エラー: 保存する動作配列が空です\n");
        return;
    }
    
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        printf("   エラー: ファイル '%s' を開けませんでした\n", filename);
        return;
    }
    
    // ファイルヘッダを書き込む
    fprintf(file, "// 通常旋回用動作配列 - HM_Nightfall-mini形式 - 生成日時: %s\n", __DATE__);
    fprintf(file, "// 動作数: %d\n\n", motion_length);
    fprintf(file, "// フォーマット:\n");
    fprintf(file, "// 200+: 直進（値は 200 + ステップ数）半区画単位\n");
    fprintf(file, "// 300: 右小回り\n");
    fprintf(file, "// 400: 左小回り\n");
    fprintf(file, "// 500: 右大回り\n");
    fprintf(file, "// 600: 左大回り\n");
    fprintf(file, "// 700+: 45°ターン 701:右入り 702:左入り 703:右出 704:左出\n");
    fprintf(file, "// 800+: V90ターン 801:右 802:左\n");
    fprintf(file, "// 900+: 135°ターン 901:右入り 902:左入り 903:右出 904:左出\n");
    fprintf(file, "// 1000+: 斜め直進\n\n");
    
    fprintf(file, "const uint16_t normal_turn_motion_count = %d;\n", motion_length);
    fprintf(file, "const uint16_t normal_turn_motions[] = {\n    ");
    
    // 動作配列をHM_Nightfall-mini形式に変換して書き込む
    for (int i = 0; i < motion_length; i++) {
        int hm_action = convert_to_hm_action(motions[i]);
        fprintf(file, "%d", hm_action);
        if (i < motion_length - 1) {
            fprintf(file, ", ");
        }
        
        // 10個ごとに改行
        if ((i + 1) % 10 == 0 && i < motion_length - 1) {
            fprintf(file, "\n    ");
        }
    }
    
    fprintf(file, "\n};\n\n");
    
    // 動作配列を人間が読める形式でも書き込む
    fprintf(file, "/* 動作配列の説明:\n");
    fprintf(file, "   ");
    for (int i = 0; i < motion_length; i++) {
        int hm_action = convert_to_hm_action(motions[i]);
        fprintf(file, "%s", get_hm_action_symbol(hm_action));
        
        if (i < motion_length - 1) {
            fprintf(file, " -> ");
        }
        
        // 10個ごとに改行
        if ((i + 1) % 10 == 0 && i < motion_length - 1) {
            fprintf(file, "\n   ");
        }
    }
    fprintf(file, "\n\n");
    
    // 詳細な説明も含める
    fprintf(file, "   詳細表示:\n   ");
    for (int i = 0; i < motion_length; i++) {
        int hm_action = convert_to_hm_action(motions[i]);
        fprintf(file, "%s", get_hm_action_name(hm_action));
        
        if (i < motion_length - 1) {
            fprintf(file, " -> ");
        }
        
        // 5個ごとに改行
        if ((i + 1) % 5 == 0 && i < motion_length - 1) {
            fprintf(file, "\n   ");
        }
    }
    fprintf(file, "\n*/\n");
    
    fclose(file);
    printf("   HM_Nightfall-mini形式の通常旋回用動作配列をファイル '%s' に保存しました\n", filename);
}
// 移動パターンを表す列挙型
typedef enum {
    MOVE_STRAIGHT,    // 直線移動
    MOVE_DIAGONAL,    // 斜め移動（連続した方向転換）
    MOVE_TURN,        // 通常の方向転換
    MOVE_FIRST        // 最初の移動
} MovePattern;

// 基本方向の数
#define DIR_BASE_MAX 4

// 方向ごとの座標オフセット
const int dx[DIR_BASE_MAX] = {0, 1, 0, -1}; // 北、東、南、西
const int dy[DIR_BASE_MAX] = {1, 0, -1, 0};

// 方向と壁情報ビットの対応
const int wall_bit[DIR_BASE_MAX] = {NORTH, EAST, SOUTH, WEST};

// 経路導出のパラメータはmaze_config.hで定義

// 関数プロトタイプ
bool can_move(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], Position current, Position next);

// 拡張ノード情報を表す構造体
typedef struct {
    float dist;                // スタートからの距離（コスト）
    bool visited;              // 訪問済みかどうか
    Position prev;             // 前のノードの座標
    Direction from_dir;        // どの方向から来たか
    Direction prev_from_dir;   // 前々回の方向（斜め検出用）
    int diagonal_count;        // 連続斜め移動カウント
    int straight_count;        // 連続直線移動カウント
} Node;

// 方向を取得する関数
Direction get_direction(Position from, Position to) {
    int dx_val = to.x - from.x;
    int dy_val = to.y - from.y;
    
    if (dx_val == 0 && dy_val == 1) return DIR_NORTH;
    if (dx_val == 1 && dy_val == 0) return DIR_EAST;
    if (dx_val == 0 && dy_val == -1) return DIR_SOUTH;
    if (dx_val == -1 && dy_val == 0) return DIR_WEST;
    
    return DIR_UNKNOWN; // 対応する方向がない場合
}

// 方向の名前を取得する関数（デバッグ用）
const char* get_direction_name(Direction dir) {
    if (dir >= 0 && dir < DIR_UNKNOWN) {
        return direction_names[dir];
    }
    return direction_names[DIR_UNKNOWN];
}

// 方向の短いシンボルを取得する関数
const char* get_direction_symbol(Direction dir) {
    if (dir >= 0 && dir < DIR_UNKNOWN) {
        return direction_symbols[dir];
    }
    return direction_symbols[DIR_UNKNOWN];
}

// 機体動作の名前を取得する関数
const char* get_motion_name(MotionType motion) {
    static char buffer[32]; // 返却値のバッファ
    
    if (motion >= MOTION_STRAIGHT_N) {
        // Nマス直進の場合
        int steps = (motion - MOTION_STRAIGHT_N) / 2 + 1;
        sprintf(buffer, "STRAIGHT_%d", steps);
        return buffer;
    } else if (motion >= 0 && motion < MOTION_UNKNOWN) {
        return motion_names[motion];
    }
    return motion_names[MOTION_UNKNOWN];
}

// 機体動作の短いシンボルを取得する関数
const char* get_motion_symbol(MotionType motion) {
    static char buffer[32]; // 返却値のバッファ
    
    if (motion >= MOTION_STRAIGHT_N) {
        // Nマス直進の場合
        int steps = (motion - MOTION_STRAIGHT_N) / 2 + 1;
        sprintf(buffer, "S%d", steps);
        return buffer;
    } else if (motion >= 0 && motion < MOTION_UNKNOWN) {
        return motion_symbols[motion];
    }
    return motion_symbols[MOTION_UNKNOWN];
}

// 座標配列から移動方向配列を生成する関数
// 返値：移動方向の配列（動的にメモリ確保）
Direction* convert_path_to_directions(Position* path, int path_length, int* dir_length) {
    if (path == NULL || path_length < 2) {
        *dir_length = 0;
        return NULL;
    }
    
    // 移動方向配列のメモリ確保
    *dir_length = path_length - 1; // 方向は座標ペアの数-1
    Direction* directions = (Direction*)malloc(*dir_length * sizeof(Direction));
    if (directions == NULL) {
        *dir_length = 0;
        return NULL;
    }
    
    // 座標ペアごとに方向を算出
    for (int i = 0; i < *dir_length; i++) {
        directions[i] = get_direction(path[i], path[i+1]);
    }
    
    return directions;
}

// 移動方向配列から機体動作配列を生成する関数
// 返値：機体動作の配列（動的にメモリ確保）
MotionType* convert_directions_to_motions(Direction* directions, int dir_length, int* motion_length) {
    if (directions == NULL || dir_length < 1) {
        *motion_length = 0;
        return NULL;
    }
    
    // 機体動作配列のメモリ確保
    *motion_length = dir_length;
    MotionType* motions = (MotionType*)malloc(*motion_length * sizeof(MotionType));
    if (motions == NULL) {
        *motion_length = 0;
        return NULL;
    }
    
    // 最初の方向を北向きと仮定
    Direction current_direction = DIR_NORTH;
    
    // 方向変化から機体動作を判定
    for (int i = 0; i < dir_length; i++) {
        Direction next_direction = directions[i];
        
        // 現在の方向と次の方向から動作を決定
        if (next_direction == current_direction) {
            // 同じ方向なら直進
            motions[i] = MOTION_STRAIGHT;
        } else if ((current_direction + 1) % 4 == next_direction) {
            // 90度右回転
            motions[i] = MOTION_TURN_RIGHT;
        } else if ((current_direction + 3) % 4 == next_direction) {
            // 90度左回転
            motions[i] = MOTION_TURN_LEFT;
        } else if ((current_direction + 2) % 4 == next_direction) {
            // 180度旋回
            motions[i] = MOTION_TURN_AROUND;
        } else {
            // 不正な方向変化
            motions[i] = MOTION_UNKNOWN;
        }
        
        // 次のループのために現在の方向を更新
        current_direction = next_direction;
    }
    
    return motions;
}

// 複数の直進動作をまとめる関数
// 例：[S, S, S, R, L] -> [S3, R, L]
// 返値：簡略化された機体動作の配列（動的にメモリ確保）
MotionType* simplify_motions(MotionType* motions, int motion_length, int* simplified_length) {
    if (motions == NULL || motion_length < 1) {
        *simplified_length = 0;
        return NULL;
    }
    
    // 簡略化後の機体動作配列のメモリ確保（最大で元の長さと同じ）
    MotionType* simplified = (MotionType*)malloc(motion_length * sizeof(MotionType));
    if (simplified == NULL) {
        *simplified_length = 0;
        return NULL;
    }
    
    int current_index = 0; // simplifiedにおける現在のインデックス
    MotionType current_motion = motions[0]; // 現在処理している動作
    int count = 1; // 現在の動作のカウント
    
    // モーション配列を走査
    for (int i = 1; i < motion_length; i++) {
        if (motions[i] == current_motion && current_motion == MOTION_STRAIGHT) {
            // 現在の動作が直進で続いている場合、カウントを増やす
            count++;
        } else {
            // 直進以外の場合、または動作が変わった場合
            if (current_motion == MOTION_STRAIGHT && count > 1) {
                // 直進の場合、カウントを加えて結果配列に追加
                simplified[current_index++] = MOTION_STRAIGHT_N + (count - 1) * 2;
            } else {
                // 直進以外の場合はそのまま結果配列に追加
                simplified[current_index++] = current_motion;
            }
            
            // 新しい動作の処理を開始
            current_motion = motions[i];
            count = 1;
        }
    }
    
    // 最後の動作を結果配列に追加
    if (current_motion == MOTION_STRAIGHT && count > 1) {
        simplified[current_index++] = MOTION_STRAIGHT_N + (count - 1) * 2;
    } else {
        simplified[current_index++] = current_motion;
    }
    
    // 簡略化後の長さを設定
    *simplified_length = current_index;
    
    return simplified;
}

// 方向から方向への変化が斜め移動パターンかどうかを判定
bool is_diagonal_pattern(Direction prev_dir, Direction current_dir, Direction next_dir) {
    // 斜め移動のパターン：
    // 1. 北→東→北→東... または東→北→東→北...
    if ((prev_dir == DIR_NORTH && current_dir == DIR_EAST && next_dir == DIR_NORTH) ||
        (prev_dir == DIR_EAST && current_dir == DIR_NORTH && next_dir == DIR_EAST)) {
        return true;
    }
    
    // 2. 北→西→北→西... または西→北→西→北...
    if ((prev_dir == DIR_NORTH && current_dir == DIR_WEST && next_dir == DIR_NORTH) ||
        (prev_dir == DIR_WEST && current_dir == DIR_NORTH && next_dir == DIR_WEST)) {
        return true;
    }
    
    // 3. 南→東→南→東... または東→南→東→南...
    if ((prev_dir == DIR_SOUTH && current_dir == DIR_EAST && next_dir == DIR_SOUTH) ||
        (prev_dir == DIR_EAST && current_dir == DIR_SOUTH && next_dir == DIR_EAST)) {
        return true;
    }
    
    // 4. 南→西→南→西... または西→南→西→南...
    if ((prev_dir == DIR_SOUTH && current_dir == DIR_WEST && next_dir == DIR_SOUTH) ||
        (prev_dir == DIR_WEST && current_dir == DIR_SOUTH && next_dir == DIR_WEST)) {
        return true;
    }
    
    return false;
}

// いずれかのゴールに到達したか確認する関数
bool is_goal(Position pos) {
    for (int i = 0; i < GOAL_COUNT; i++) {
        if (pos.x == GOAL_POSITIONS[i].x && pos.y == GOAL_POSITIONS[i].y) {
            return true;
        }
    }
    return false;
}

// 到達したゴールのインデックスを取得する関数
int get_reached_goal_index(Position pos) {
    for (int i = 0; i < GOAL_COUNT; i++) {
        if (pos.x == GOAL_POSITIONS[i].x && pos.y == GOAL_POSITIONS[i].y) {
            return i;
        }
    }
    return -1; // ゴールに到達していない場合
}

// 同じ方向に続けて移動可能か確認する関数
bool can_continue_in_direction(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], Position current, Direction dir) {
    // 次の位置を計算
    Position next = {current.x + dx[dir], current.y + dy[dir]};
    
    // 迷路の範囲内かつ壁がないか確認
    return (next.x >= 0 && next.x < MAZE_SIZE_X && next.y >= 0 && next.y < MAZE_SIZE_Y) && 
           can_move(maze, current, next);
}

// ゴール到達後の経路を壁に当たるまで延長する関数
int extend_path_after_goal(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], Position* path, int path_length, int max_length, Direction last_dir) {
    if (path_length <= 0 || last_dir == DIR_UNKNOWN) {
        return path_length; // 延長できない場合
    }
    
    if (path == NULL || path_length >= max_length) {
        printf("   警告: 経路延長のためのメモリが不足しています\n");
        return path_length;
    }
    
    Position current = path[path_length - 1]; // 現在の位置（ゴール）
    int extension_count = 0; // 経路延長回数
    
    // 同じ方向に続けて移動可能な限り延長、ただし最大MAZE_SIZE_Xまで
    while (can_continue_in_direction(maze, current, last_dir) && path_length < max_length && extension_count < MAZE_SIZE_X) {
        // 次の位置を計算
        Position next = {current.x + dx[last_dir], current.y + dy[last_dir]};
        
        // 経路に追加
        path[path_length++] = next;
        current = next;
        extension_count++;
    }
    
    printf("   経路延長: ゴール通過後に %d セル延長しました\n", extension_count);
    return path_length;
}

// 区画中心間の移動可能性を確認する関数
bool can_move(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], Position current, Position next) {
    // 移動先が迷路外の場合は移動不可
    if (next.x < 0 || next.x >= MAZE_SIZE_X || next.y < 0 || next.y >= MAZE_SIZE_Y) {
        return false;
    }
    
    // 差分を計算
    int dx_val = next.x - current.x;
    int dy_val = next.y - current.y;
    
    // 陸続した区画のみ移動可能（上下左右のみ）
    if ((abs(dx_val) == 1 && dy_val == 0) || (dx_val == 0 && abs(dy_val) == 1)) {
        Direction dir;
        
        // 移動方向を判定
        if (dx_val == 0 && dy_val == 1) dir = DIR_NORTH;
        else if (dx_val == 1 && dy_val == 0) dir = DIR_EAST;
        else if (dx_val == 0 && dy_val == -1) dir = DIR_SOUTH;
        else dir = DIR_WEST;
        
        // 壁がないか確認
        if (maze[current.y][current.x] & wall_bit[dir]) {
            return false; // 壁がある場合は移動不可
        }
        return true; // 壁がない場合は移動可能
    }
    
    // それ以外の移動は不可
    return false;
}

// 移動パターンを判定する関数
MovePattern determine_move_pattern(Node* current_node, Direction next_dir) {
    // 初回の移動
    if (current_node->prev.x < 0) {
        return MOVE_FIRST;
    }
    
    // 直前の移動方向
    Direction current_dir = current_node->from_dir;
    
    // 同じ方向への移動（直線）
    if (current_dir == next_dir) {
        return MOVE_STRAIGHT;
    }
    
    // 前々回の移動方向が記録されている場合
    if (current_node->diagonal_count > 0) {
        // 前々回、前回、今回の方向で斜め移動パターンを形成するか確認
        Direction prev_dir = current_node->prev_from_dir;
        
        if (is_diagonal_pattern(prev_dir, current_dir, next_dir)) {
            return MOVE_DIAGONAL;
        }
    }
    
    // それ以外は通常の方向転換
    return MOVE_TURN;
}

// 移動コストを計算する関数
float calculate_move_cost(Node* current_node, Direction next_dir) {
    MovePattern pattern = determine_move_pattern(current_node, next_dir);
    float cost;
    
    switch (pattern) {
        case MOVE_STRAIGHT:
            // 直線移動が継続する場合はさらにコスト減少（安全な割引係数を使用）
            cost = MOVE_COST_STRAIGHT - (STRAIGHT_DISCOUNT * current_node->straight_count);
            break;
        
        case MOVE_DIAGONAL:
            // 斜め移動が継続する場合はさらにコスト減少（安全な割引係数を使用）
            cost = MOVE_COST_DIAGONAL - (DIAGONAL_DISCOUNT * current_node->diagonal_count);
            break;
        
        case MOVE_TURN:
            cost = MOVE_COST_NORMAL + TURN_PENALTY;
            break;
        
        case MOVE_FIRST:
        default:
            cost = MOVE_COST_NORMAL;
            break;
    }
    
    // 最小コストを保証するセーフティネット
    return (cost < MOVE_COST_MIN) ? MOVE_COST_MIN : cost;
}

// 斜め移動カウントを更新する関数
int update_diagonal_count(Node* current_node, Direction next_dir) {
    // 初回の移動
    if (current_node->prev.x < 0) {
        return 0;
    }
    
    // 直前の移動方向
    Direction current_dir = current_node->from_dir;
    
    // 同じ方向への移動（直線）
    if (current_dir == next_dir) {
        return 0;
    }
    
    // 前々回の移動方向が記録されている場合
    if (current_node->diagonal_count > 0) {
        // 前々回、前回、今回の方向で斜め移動パターンを形成するか確認
        Direction prev_dir = current_node->prev_from_dir;
        
        if (is_diagonal_pattern(prev_dir, current_dir, next_dir)) {
            // 斜め移動カウントを増加（最大32まで - 迷路の最大サイズに合わせる）
            return current_node->diagonal_count < 32 ? current_node->diagonal_count + 1 : 32;
        }
    }
    
    // 新しい方向転換パターンの始まり
    return 1;
}

// 直線移動カウントを更新する関数
int update_straight_count(Node* current_node, Direction next_dir) {
    // 初回の移動
    if (current_node->prev.x < 0) {
        return 0;
    }
    
    // 直前の移動方向
    Direction current_dir = current_node->from_dir;
    
    // 同じ方向への移動（直線）
    if (current_dir == next_dir) {
        // 直線移動カウントを増加（最大32まで - 迷路の最大サイズに合わせる）
        return current_node->straight_count < 32 ? current_node->straight_count + 1 : 32;
    }
    
    // 方向転換がある場合はカウントリセット
    return 0;
}

// 改良版ダイクストラ法による経路探索関数
// 複数ゴール対応版
Position* find_shortest_path(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], 
                           Position start, Position* reached_goal, int* path_length) {
    // ノード情報の配列
    Node nodes[MAZE_SIZE_Y][MAZE_SIZE_X];
    
    // ノード情報の初期化
    for (int y = 0; y < MAZE_SIZE_Y; y++) {
        for (int x = 0; x < MAZE_SIZE_X; x++) {
            nodes[y][x].dist = FLT_MAX;
            nodes[y][x].visited = false;
            nodes[y][x].prev.x = -1;
            nodes[y][x].prev.y = -1;
            nodes[y][x].from_dir = DIR_UNKNOWN;
            nodes[y][x].prev_from_dir = DIR_UNKNOWN;
            nodes[y][x].diagonal_count = 0;
            nodes[y][x].straight_count = 0;
        }
    }
    
    // スタートノードの初期化
    nodes[start.y][start.x].dist = 0;
    
    // ダイクストラ法による探索
    bool found = false;
    
    while (!found) {
        // 最小距離の未訪問ノードを探す
        float min_dist = FLT_MAX;
        Position current = {-1, -1};
        
        for (int y = 0; y < MAZE_SIZE_Y; y++) {
            for (int x = 0; x < MAZE_SIZE_X; x++) {
                if (!nodes[y][x].visited && nodes[y][x].dist < min_dist) {
                    min_dist = nodes[y][x].dist;
                    current.x = x;
                    current.y = y;
                }
            }
        }
        
        // 未訪問ノードが見つからない場合は終了
        if (current.x == -1 || current.y == -1) {
            break;
        }
        
        // ゴールに到達した場合は探索終了
        if (is_goal(current)) {
            found = true;
            // 到達したゴールを保存
            *reached_goal = current;
            break;
        }
        
        // 現在ノードを訪問済みにする
        nodes[current.y][current.x].visited = true;
        
        // 上下左右の4方向を確認
        for (int i = 0; i < DIR_BASE_MAX; i++) {
            Position next;
            next.x = current.x + dx[i];
            next.y = current.y + dy[i];
            
            // 移動可能かチェック
            if (can_move(maze, current, next)) {
                // 現在のノードのポインタ
                Node* current_node = &nodes[current.y][current.x];
                
                // 移動コストを計算（直線と斜め優先）
                float move_cost = calculate_move_cost(current_node, (Direction)i);
                
                // 新しい総コストを計算
                float new_dist = current_node->dist + move_cost;
                
                // より短い経路が見つかった場合は更新
                if (new_dist < nodes[next.y][next.x].dist) {
                    nodes[next.y][next.x].dist = new_dist;
                    nodes[next.y][next.x].prev = current;
                    nodes[next.y][next.x].prev_from_dir = current_node->from_dir;
                    nodes[next.y][next.x].from_dir = (Direction)i;
                    nodes[next.y][next.x].diagonal_count = update_diagonal_count(current_node, (Direction)i);
                    nodes[next.y][next.x].straight_count = update_straight_count(current_node, (Direction)i);
                }
            }
        }
    }
    
    // 経路が見つからなかった場合
    if (!found) {
        *path_length = 0;
        return NULL;
    }
    
    // 経路の長さを数える
    int length = 1; // ゴール自身を含む
    Position current = *reached_goal;
    
    while (!(current.x == start.x && current.y == start.y)) {
        length++;
        current = nodes[current.y][current.x].prev;
        
        // 循環や不正な経路を防ぐ
        if (current.x < 0 || current.y < 0) {
            *path_length = 0;
            return NULL;
        }
    }
    
    // 経路延長機能を考慮して、十分なメモリを確保
    int max_path_length = MAZE_SIZE_X * MAZE_SIZE_Y * 2; // 最大経路長（安全値）
    Position* path = (Position*)malloc(max_path_length * sizeof(Position));
    if (path == NULL) {
        printf("   メモリ確保失敗: 経路用配列\n");
        *path_length = 0;
        return NULL;
    }
    
    // 経路の長さを安全な値に設定
    
    // 経路をスタートからゴールへの順に保存
    current = *reached_goal;
    int i = length - 1;
    path[i] = current;
    
    while (i > 0) {
        i--;
        current = nodes[current.y][current.x].prev;
        path[i] = current;
    }
    
    // ゴール到達後の経路を壁に当たるまで延長
    if (length > 1) {
        // 最後の移動方向を取得
        Direction last_dir = get_direction(path[length-2], path[length-1]);
        
        // ゴール到達後の経路を延長
        int new_length = extend_path_after_goal(maze, path, length, max_path_length, last_dir);
        
        if (new_length > length) {
            printf("   経路延長: ゴール到達後に %d セル延長しました\n", new_length - length);
            length = new_length;
        }
    }
    
    // 経路の長さを設定
    *path_length = length;
    
    // 経路の移動パターンを分析して表示
    printf("   経路の移動パターン分析:\n");
    int straight_segment_count = 0;  // 直線区間の数
    int max_straight_length = 0;     // 最長直線長
    int current_straight_length = 0; // 現在の直線長
    int diagonal_count = 0;          // 斜め移動の回数
    int turn_count = 0;              // 方向転換の回数
    
    Direction prev_dir = DIR_UNKNOWN;
    Direction current_dir = DIR_UNKNOWN;
    Direction next_dir;
    
    for (i = 0; i < length - 1; i++) {
        // 現在の移動方向
        next_dir = get_direction(path[i], path[i+1]);
        
        // 初回の移動以降
        if (i > 0) {
            prev_dir = current_dir;
            current_dir = next_dir;
            
            // 移動パターンの判定
            if (prev_dir == current_dir) {
                // 直線移動
                current_straight_length++;
            } else {
                // 直線終了
                if (current_straight_length > 0) {
                    straight_segment_count++;
                    // 最長直線長を更新
                    if (current_straight_length > max_straight_length) {
                        max_straight_length = current_straight_length;
                    }
                }
                current_straight_length = 0;
                
                if (i > 1) {
                    Direction prev_prev_dir = get_direction(path[i-2], path[i-1]);
                    if (is_diagonal_pattern(prev_prev_dir, prev_dir, current_dir)) {
                        // 斜め移動パターン
                        diagonal_count++;
                    } else {
                        // 通常の方向転換
                        turn_count++;
                    }
                } else {
                    // 最初の方向転換
                    turn_count++;
                }
            }
        } else {
            current_dir = next_dir;
        }
    }
    
    // 最後の直線セグメントを処理
    if (current_straight_length > 0) {
        straight_segment_count++;
        if (current_straight_length > max_straight_length) {
            max_straight_length = current_straight_length;
        }
    }
    
    printf("   - 直線移動: %d区間（最長: %dセル）\n", straight_segment_count, max_straight_length);
    printf("   - 斜め移動: %d回\n", diagonal_count);
    printf("   - 方向転換: %d回\n", turn_count);
    
    // 経路を返す
    return path;
}

// 迷路の表示関数
void print_maze(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], Position start) {
    // 迷路の上部境界線を表示
    for (int x = 0; x < MAZE_SIZE_X; x++) {
        printf("+---");
    }
    printf("+\n");
    
    // 迷路の各行を表示
    for (int y = MAZE_SIZE_Y - 1; y >= 0; y--) {  // y座標は南西(0,0)から始まるため、上から表示するには逆順に
        // 水平壁の処理
        printf("|");
        for (int x = 0; x < MAZE_SIZE_X; x++) {
            // 特別なマスの表示（スタートとゴール）
            Position current_pos = {x, y};
            if (x == start.x && y == start.y) {
                printf(" S ");
            } else if (is_goal(current_pos)) {
                // ゴールのインデックスを取得
                int goal_idx = get_reached_goal_index(current_pos);
                printf("G%d ", goal_idx + 1); // 1始まりで表示
            } else {
                printf("   ");
            }
            
            // 東側の壁を表示
            if (maze[y][x] & EAST) {
                printf("|");
            } else {
                printf(" ");
            }
        }
        printf("\n");
        
        // 各セルの南側の壁を表示
        printf("+");
        for (int x = 0; x < MAZE_SIZE_X; x++) {
            // 南側の壁を表示
            if (maze[y][x] & SOUTH) {
                printf("---");
            } else {
                printf("   ");
            }
            printf("+");
        }
        printf("\n");
    }
}

// 経路を含めて迷路を表示する関数
void print_maze_with_path(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], 
                          Position start, Position reached_goal,
                          Position* path, int path_length) {
    // 経路上の区画を記録する配列
    bool is_path[MAZE_SIZE_Y][MAZE_SIZE_X] = {0};
    char path_symbol[MAZE_SIZE_Y][MAZE_SIZE_X] = {0}; // 経路の表示記号
    bool is_after_goal[MAZE_SIZE_Y][MAZE_SIZE_X] = {0}; // ゴール通過後の経路かどうか
    
    // ゴール到達インデックスを記録
    int goal_index = -1;
    for (int i = 0; i < path_length; i++) {
        if (is_goal(path[i])) {
            goal_index = i;
            break;
        }
    }
    
    // 経路上の区画をマーク
    for (int i = 0; i < path_length; i++) {
        is_path[path[i].y][path[i].x] = true;
        
        // ゴール通過後の経路をマーク
        if (goal_index >= 0 && i > goal_index) {
            is_after_goal[path[i].y][path[i].x] = true;
        }
        
        // 経路の方向と記号を設定
        if (i < path_length - 1) {
            Direction dir = get_direction(path[i], path[i+1]);
            
            // 通常の方向記号（ASCII）
            switch (dir) {
                case DIR_NORTH: path_symbol[path[i].y][path[i].x] = '^'; break;
                case DIR_EAST:  path_symbol[path[i].y][path[i].x] = '>'; break;
                case DIR_SOUTH: path_symbol[path[i].y][path[i].x] = 'v'; break;
                case DIR_WEST:  path_symbol[path[i].y][path[i].x] = '<'; break;
                default:        path_symbol[path[i].y][path[i].x] = '*'; break;
            }
            
            // 斜め移動パターンの検出（3つ以上のセルが必要）
            if (i > 0 && i < path_length - 2) {
                Direction prev_dir = get_direction(path[i-1], path[i]);
                Direction curr_dir = dir;
                Direction next_dir = get_direction(path[i+1], path[i+2]);
                
                // 斜め移動パターンを検出した場合、斜め記号に変更
                if (is_diagonal_pattern(prev_dir, curr_dir, next_dir)) {
                    if ((prev_dir == DIR_NORTH && curr_dir == DIR_EAST) ||
                        (prev_dir == DIR_EAST && curr_dir == DIR_NORTH)) {
                        path_symbol[path[i].y][path[i].x] = '/';  // 北東方向
                    } else if ((prev_dir == DIR_NORTH && curr_dir == DIR_WEST) ||
                               (prev_dir == DIR_WEST && curr_dir == DIR_NORTH)) {
                        path_symbol[path[i].y][path[i].x] = '\\'; // 北西方向
                    } else if ((prev_dir == DIR_SOUTH && curr_dir == DIR_EAST) ||
                               (prev_dir == DIR_EAST && curr_dir == DIR_SOUTH)) {
                        path_symbol[path[i].y][path[i].x] = '\\'; // 南東方向
                    } else if ((prev_dir == DIR_SOUTH && curr_dir == DIR_WEST) ||
                               (prev_dir == DIR_WEST && curr_dir == DIR_SOUTH)) {
                        path_symbol[path[i].y][path[i].x] = '/';  // 南西方向
                    }
                }
            }
        }
    }
    
    // 迷路の上部境界線を表示
    for (int x = 0; x < MAZE_SIZE_X; x++) {
        printf("+---");
    }
    printf("+\n");
    
    // 迷路の各行を表示
    for (int y = MAZE_SIZE_Y - 1; y >= 0; y--) {  // y座標は南西(0,0)から始まるため、上から表示するには逆順に
        // 水平壁の処理
        printf("|");
        for (int x = 0; x < MAZE_SIZE_X; x++) {
            // 特別なマスの表示（スタートとゴールと経路）
            Position current_pos = {x, y};
            if (x == start.x && y == start.y) {
                printf(" S ");
            } else if (is_goal(current_pos)) {
                // ゴールのインデックスを取得
                int goal_idx = get_reached_goal_index(current_pos);
                printf("G%d ", goal_idx + 1); // 1始まりで表示
            } else if (is_path[y][x]) {
                // ゴール通過後の経路は強調表示
                if (is_after_goal[y][x]) {
                    printf("!%c!", path_symbol[y][x]); // ゴール通過後は「!」で囲む
                } else {
                    // 通常の経路表示
                    printf(" %c ", path_symbol[y][x]);
                }
            } else {
                printf("   ");
            }
            
            // 東側の壁を表示
            if (maze[y][x] & EAST) {
                printf("|");
            } else {
                printf(" ");
            }
        }
        printf("\n");
        
        // 各セルの南側の壁を表示
        printf("+");
        for (int x = 0; x < MAZE_SIZE_X; x++) {
            // 南側の壁を表示
            if (maze[y][x] & SOUTH) {
                printf("---");
            } else {
                printf("   ");
            }
            printf("+");
        }
        printf("\n");
    }
}

int main() {
    printf("=== マイクロマウス迷路ソルバー（斜め優先版）===\n\n");
    
    // スタートの設定
    Position start = {0, 0};
    Position reached_goal; // 到達したゴール座標
    
    printf("1. 基本情報\n");
    printf("   迷路サイズ: %d x %d\n", MAZE_SIZE_X, MAZE_SIZE_Y);
    printf("   スタート: (%d,%d)\n", start.x, start.y);
    printf("   ゴール座標: %d箇所\n", GOAL_COUNT);
    for (int i = 0; i < GOAL_COUNT; i++) {
        printf("     - ゴール%d: (%d,%d)\n", i+1, GOAL_POSITIONS[i].x, GOAL_POSITIONS[i].y);
    }
    printf("   コスト設定:\n");
    printf("   - 通常移動: %.1f\n", MOVE_COST_NORMAL);
    printf("   - 直線移動: %.1f（継続するほど減少、割引係数: %.3f）\n", MOVE_COST_STRAIGHT, STRAIGHT_DISCOUNT);
    printf("   - 斜め移動: %.1f（継続するほど減少、割引係数: %.3f）\n", MOVE_COST_DIAGONAL, DIAGONAL_DISCOUNT);
   printf("   - 最小コスト: %.2f（セーフティネット）\n", MOVE_COST_MIN);
    printf("   - 方向転換ペナルティ: %.1f\n\n", TURN_PENALTY);
    
    // 迷路データの確認
    printf("2. 迷路データ確認\n");
    printf("   (0,0)の壁情報: 0x%x\n", default_maze[0][0]);
    printf("   存在する壁: ");
    if (default_maze[0][0] & NORTH) printf("北 ");
    if (default_maze[0][0] & EAST) printf("東 ");
    if (default_maze[0][0] & SOUTH) printf("南 ");
    if (default_maze[0][0] & WEST) printf("西 ");
    printf("\n\n");
    
    // 移動可能性チェック
    printf("3. 移動可能性チェック\n");
    Position north = {0, 1};
    Position east = {1, 0};
    printf("   (0,0)から北への移動: %s\n", can_move(default_maze, start, north) ? "可能" : "不可");
    printf("   (0,0)から東への移動: %s\n\n", can_move(default_maze, start, east) ? "可能" : "不可");
    
    // 斜め優先ダイクストラ法での経路導出
    printf("4. 斜め優先ダイクストラ法による経路導出\n");
    int path_length = 0;
    Position* path = find_shortest_path(default_maze, start, &reached_goal, &path_length);
    
    if (path == NULL) {
        printf("   経路が見つかりませんでした (path = NULL)\n\n");
        // 迷路のみ表示
        printf("5. 迷路表示\n");
        print_maze(default_maze, start);
    } else if (path_length == 0) {
        printf("   経路が見つかりませんでした (path_length = 0)\n\n");
        // 迷路のみ表示
        printf("5. 迷路表示\n");
        print_maze(default_maze, start);
        free(path);
    } else {
        printf("   経路が見つかりました! 長さ: %d\n", path_length);
        printf("   経路: ");
        for (int i = 0; i < path_length; i++) {
            printf("(%d,%d)", path[i].x, path[i].y);
            if (i < path_length - 1) printf(" -> ");
            
            // 10セルごとに改行
            if ((i + 1) % 10 == 0 && i < path_length - 1) {
                printf("\n         ");
            }
        }
        printf("\n\n");
        
        // 座標配列から移動方向配列に変換
        int dir_length = 0;
        Direction* directions = convert_path_to_directions(path, path_length, &dir_length);
        
        if (directions != NULL) {
            printf("   移動方向: ");
            for (int i = 0; i < dir_length; i++) {
                printf("%s", get_direction_symbol(directions[i]));
                if (i < dir_length - 1) printf(" -> ");
                
                // 20方向ごとに改行
                if ((i + 1) % 20 == 0 && i < dir_length - 1) {
                    printf("\n         ");
                }
            }
            printf("\n\n");
            
            // 方向を長い形式で表示
            printf("   移動方向（詳細）: \n         ");
            for (int i = 0; i < dir_length; i++) {
                printf("%s", get_direction_name(directions[i]));
                if (i < dir_length - 1) printf(" -> ");
                
                // 5方向ごとに改行
                if ((i + 1) % 5 == 0 && i < dir_length - 1) {
                    printf("\n         ");
                }
            }
            printf("\n\n");
            
            // 移動方向から機体動作に変換
            int motion_length = 0;
            MotionType* motions = convert_directions_to_motions(directions, dir_length, &motion_length);
            
            if (motions != NULL) {
                printf("   機体動作: ");
                for (int i = 0; i < motion_length; i++) {
                    printf("%s", get_motion_symbol(motions[i]));
                    if (i < motion_length - 1) printf(" -> ");
                    
                    // 20動作ごとに改行
                    if ((i + 1) % 20 == 0 && i < motion_length - 1) {
                        printf("\n         ");
                    }
                }
                printf("\n\n");
                
                // 動作を長い形式で表示
                printf("   機体動作（詳細）: \n         ");
                for (int i = 0; i < motion_length; i++) {
                    printf("%s", get_motion_name(motions[i]));
                    if (i < motion_length - 1) printf(" -> ");
                    
                    // 5動作ごとに改行
                    if ((i + 1) % 5 == 0 && i < motion_length - 1) {
                        printf("\n         ");
                    }
                }
                printf("\n\n");
                
                // 機体動作を簡略化（連続する直進をまとめる）
                int simplified_length = 0;
                MotionType* simplified_motions = simplify_motions(motions, motion_length, &simplified_length);
                
                if (simplified_motions != NULL) {
                    printf("   簡略化された機体動作: ");
                    for (int i = 0; i < simplified_length; i++) {
                        printf("%s", get_motion_symbol(simplified_motions[i]));
                        if (i < simplified_length - 1) printf(" -> ");
                        
                        // 20動作ごとに改行
                        if ((i + 1) % 20 == 0 && i < simplified_length - 1) {
                            printf("\n         ");
                        }
                    }
                    printf("\n\n");
                    
                    // 簡略化された動作を長い形式で表示
                    printf("   簡略化された機体動作（詳細）: \n         ");
                    for (int i = 0; i < simplified_length; i++) {
                        printf("%s", get_motion_name(simplified_motions[i]));
                        if (i < simplified_length - 1) printf(" -> ");
                        
                        // 5動作ごとに改行
                        if ((i + 1) % 5 == 0 && i < simplified_length - 1) {
                            printf("\n         ");
                        }
                    }
                    printf("\n\n");
                    
                    // 通常旋回用の動作配列をファイルに保存（HM_Nightfall-mini形式）
                    printf("   HM_Nightfall-mini形式の通常旋回用動作配列をファイルに保存します...\n");
                    save_normal_turn_motions_to_file(simplified_motions, simplified_length, "hm_normal_turn_motions.h");
                    
                    // メモリ解放
                    free(simplified_motions);
                }
                
                // 機体動作の分析
                int straight_count = 0;
                int right_turn_count = 0;
                int left_turn_count = 0;
                int turn_around_count = 0;
                int total_cells = 0; // 直進の総マス数
                
                for (int i = 0; i < motion_length; i++) {
                    if (motions[i] >= MOTION_STRAIGHT_N) {
                        // Nマス直進の場合、マス数を計算
                        int steps = (motions[i] - MOTION_STRAIGHT_N) / 2 + 1;
                        total_cells += steps;
                    } else {
                        switch (motions[i]) {
                            case MOTION_STRAIGHT: straight_count++; total_cells++; break;
                            case MOTION_TURN_RIGHT: right_turn_count++; break;
                            case MOTION_TURN_LEFT: left_turn_count++; break;
                            case MOTION_TURN_AROUND: turn_around_count++; break;
                            default: break;
                        }
                    }
                }
                
                printf("   機体動作の分析:\n");
                printf("     - 直進: %d回 (合計%dマス)\n", straight_count, total_cells);
                printf("     - 右折: %d回\n", right_turn_count);
                printf("     - 左折: %d回\n", left_turn_count);
                printf("     - 旋回: %d回\n\n", turn_around_count);
                
                // メモリ解放
                free(motions);
            }
            
            // 方向配列のメモリ解放
            free(directions);
        }
        
        // 経路付き迷路を表示
        printf("5. 経路付き迷路（斜め移動表示）\n");
        print_maze_with_path(default_maze, start, reached_goal, path, path_length);
        
        // メモリ解放
        free(path);
    }
    
    return 0;
}
