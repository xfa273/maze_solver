/**
 * マイクロマウス迷路ソルバー（斜め優先版）
 * 直線と斜め移動を優先する経路探索アルゴリズム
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

// 方向を表す列挙
typedef enum {
    DIR_NORTH = 0,
    DIR_EAST,
    DIR_SOUTH,
    DIR_WEST,
    DIR_MAX,
    DIR_UNKNOWN = -1
} Direction;

// 移動パターンを表す列挙型
typedef enum {
    MOVE_STRAIGHT,    // 直線移動
    MOVE_DIAGONAL,    // 斜め移動（連続した方向転換）
    MOVE_TURN,        // 通常の方向転換
    MOVE_FIRST        // 最初の移動
} MovePattern;

// 方向ごとの座標オフセット
const int dx[DIR_MAX] = {0, 1, 0, -1}; // 北、東、南、西
const int dy[DIR_MAX] = {1, 0, -1, 0};

// 方向と壁情報ビットの対応
const int wall_bit[DIR_MAX] = {NORTH, EAST, SOUTH, WEST};

// コスト設定
#define MOVE_COST_NORMAL     1.0f    // 通常の移動コスト
#define MOVE_COST_STRAIGHT   0.8f    // 直線移動時の割引コスト
#define MOVE_COST_DIAGONAL   0.85f   // 斜め移動時の割引コスト
#define TURN_PENALTY         0.2f    // 方向転換時のペナルティ

// 拡張ノード情報を表す構造体
typedef struct {
    float dist;                // スタートからの距離（コスト）
    bool visited;              // 訪問済みかどうか
    Position prev;             // 前のノードの座標
    Direction from_dir;        // どの方向から来たか
    Direction prev_from_dir;   // 前々回の方向（斜め検出用）
    int diagonal_count;        // 連続斜め移動カウント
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
    switch (dir) {
        case DIR_NORTH: return "北";
        case DIR_EAST:  return "東";
        case DIR_SOUTH: return "南";
        case DIR_WEST:  return "西";
        default:        return "不明";
    }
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
    
    switch (pattern) {
        case MOVE_STRAIGHT:
            return MOVE_COST_STRAIGHT;
        
        case MOVE_DIAGONAL:
            // 斜め移動が継続する場合はさらにコスト減少
            return MOVE_COST_DIAGONAL - (0.01f * current_node->diagonal_count);
        
        case MOVE_TURN:
            return MOVE_COST_NORMAL + TURN_PENALTY;
        
        case MOVE_FIRST:
        default:
            return MOVE_COST_NORMAL;
    }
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
            // 斜め移動カウントを増加（最大10まで）
            return current_node->diagonal_count < 10 ? current_node->diagonal_count + 1 : 10;
        }
    }
    
    // 新しい方向転換パターンの始まり
    return 1;
}

// 改良版ダイクストラ法による経路探索関数
Position* find_shortest_path(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], 
                           Position start, Position goal, int* path_length) {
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
        if (current.x == goal.x && current.y == goal.y) {
            found = true;
            break;
        }
        
        // 現在ノードを訪問済みにする
        nodes[current.y][current.x].visited = true;
        
        // 上下左右の4方向を確認
        for (int i = 0; i < DIR_MAX; i++) {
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
    Position current = goal;
    
    while (!(current.x == start.x && current.y == start.y)) {
        length++;
        current = nodes[current.y][current.x].prev;
        
        // 循環や不正な経路を防ぐ
        if (current.x < 0 || current.y < 0) {
            *path_length = 0;
            return NULL;
        }
    }
    
    // 経路を保存する配列を確保
    Position* path = (Position*)malloc(length * sizeof(Position));
    if (path == NULL) {
        *path_length = 0;
        return NULL;
    }
    
    // 経路をスタートからゴールへの順に保存
    current = goal;
    int i = length - 1;
    path[i] = current;
    
    while (i > 0) {
        i--;
        current = nodes[current.y][current.x].prev;
        path[i] = current;
    }
    
    // 経路の長さを設定
    *path_length = length;
    
    // 経路の移動パターンを分析して表示
    printf("   経路の移動パターン分析:\n");
    int straight_count = 0;
    int diagonal_count = 0;
    int turn_count = 0;
    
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
                straight_count++;
            } else if (i > 1) {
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
        } else {
            current_dir = next_dir;
        }
    }
    
    printf("   - 直線移動: %d回\n", straight_count);
    printf("   - 斜め移動: %d回\n", diagonal_count);
    printf("   - 方向転換: %d回\n", turn_count);
    
    // 経路を返す
    return path;
}

// 迷路の表示関数
void print_maze(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], Position start, Position goal) {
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
            if (x == start.x && y == start.y) {
                printf(" S ");
            } else if (x == goal.x && y == goal.y) {
                printf(" G ");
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
                          Position start, Position goal,
                          Position* path, int path_length) {
    // 経路上の区画を記録する配列
    bool is_path[MAZE_SIZE_Y][MAZE_SIZE_X] = {0};
    char path_symbol[MAZE_SIZE_Y][MAZE_SIZE_X] = {0}; // 経路の表示記号
    
    // 経路上の区画をマーク
    for (int i = 0; i < path_length; i++) {
        is_path[path[i].y][path[i].x] = true;
        
        // 経路の方向と記号を設定
        if (i < path_length - 1) {
            Direction dir = get_direction(path[i], path[i+1]);
            
            // 通常の方向矢印
            switch (dir) {
                case DIR_NORTH: path_symbol[path[i].y][path[i].x] = '↑'; break;
                case DIR_EAST:  path_symbol[path[i].y][path[i].x] = '→'; break;
                case DIR_SOUTH: path_symbol[path[i].y][path[i].x] = '↓'; break;
                case DIR_WEST:  path_symbol[path[i].y][path[i].x] = '←'; break;
                default:        path_symbol[path[i].y][path[i].x] = '*'; break;
            }
            
            // 斜め移動パターンの検出（3つ以上のセルが必要）
            if (i > 0 && i < path_length - 2) {
                Direction prev_dir = get_direction(path[i-1], path[i]);
                Direction curr_dir = dir;
                Direction next_dir = get_direction(path[i+1], path[i+2]);
                
                // 斜め移動パターンを検出した場合、斜め矢印に変更
                if (is_diagonal_pattern(prev_dir, curr_dir, next_dir)) {
                    if ((prev_dir == DIR_NORTH && curr_dir == DIR_EAST) ||
                        (prev_dir == DIR_EAST && curr_dir == DIR_NORTH)) {
                        path_symbol[path[i].y][path[i].x] = '↗';
                    } else if ((prev_dir == DIR_NORTH && curr_dir == DIR_WEST) ||
                               (prev_dir == DIR_WEST && curr_dir == DIR_NORTH)) {
                        path_symbol[path[i].y][path[i].x] = '↖';
                    } else if ((prev_dir == DIR_SOUTH && curr_dir == DIR_EAST) ||
                               (prev_dir == DIR_EAST && curr_dir == DIR_SOUTH)) {
                        path_symbol[path[i].y][path[i].x] = '↘';
                    } else if ((prev_dir == DIR_SOUTH && curr_dir == DIR_WEST) ||
                               (prev_dir == DIR_WEST && curr_dir == DIR_SOUTH)) {
                        path_symbol[path[i].y][path[i].x] = '↙';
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
            if (x == start.x && y == start.y) {
                printf(" S ");
            } else if (x == goal.x && y == goal.y) {
                printf(" G ");
            } else if (is_path[y][x]) {
                // 経路上の区画：方向に応じた記号を表示
                printf(" %c ", path_symbol[y][x]);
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
    
    // スタートとゴールの設定
    Position start = {0, 0};
    Position goal = {7, 7};
    
    printf("1. 基本情報\n");
    printf("   迷路サイズ: %d x %d\n", MAZE_SIZE_X, MAZE_SIZE_Y);
    printf("   スタート: (%d,%d)\n", start.x, start.y);
    printf("   ゴール: (%d,%d)\n", goal.x, goal.y);
    printf("   コスト設定:\n");
    printf("   - 通常移動: %.1f\n", MOVE_COST_NORMAL);
    printf("   - 直線移動: %.1f\n", MOVE_COST_STRAIGHT);
    printf("   - 斜め移動: %.1f（継続するほど減少）\n", MOVE_COST_DIAGONAL);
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
    Position* path = find_shortest_path(default_maze, start, goal, &path_length);
    
    if (path == NULL) {
        printf("   経路が見つかりませんでした (path = NULL)\n\n");
        // 迷路のみ表示
        printf("5. 迷路表示\n");
        print_maze(default_maze, start, goal);
    } else if (path_length == 0) {
        printf("   経路が見つかりませんでした (path_length = 0)\n\n");
        // 迷路のみ表示
        printf("5. 迷路表示\n");
        print_maze(default_maze, start, goal);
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
        
        // 経路付き迷路を表示
        printf("5. 経路付き迷路（斜め移動表示）\n");
        print_maze_with_path(default_maze, start, goal, path, path_length);
        
        // メモリ解放
        free(path);
    }
    
    return 0;
}
