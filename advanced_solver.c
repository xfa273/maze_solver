/**
 * マイクロマウス迷路ソルバー（高度版）
 * 直線優先の経路探索アルゴリズム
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

// 方向ごとの座標オフセット
const int dx[DIR_MAX] = {0, 1, 0, -1}; // 北、東、南、西
const int dy[DIR_MAX] = {1, 0, -1, 0};

// 方向と壁情報ビットの対応
const int wall_bit[DIR_MAX] = {NORTH, EAST, SOUTH, WEST};

// コスト設定
#define MOVE_COST_NORMAL     1.0f    // 通常の移動コスト
#define MOVE_COST_STRAIGHT   0.8f    // 直線移動時の割引コスト
#define TURN_PENALTY         0.2f    // 方向転換時のペナルティ

// ノード情報を表す構造体（方向情報を追加）
typedef struct {
    float dist;           // スタートからの距離（コスト）
    bool visited;         // 訪問済みかどうか
    Position prev;        // 前のノードの座標
    Direction from_dir;   // どの方向から来たか（直線判定用）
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
                // 移動コストを計算（直線優先）
                float move_cost = MOVE_COST_NORMAL;
                
                // 現在のノードがスタートでない場合（前のノードがある場合）
                if (nodes[current.y][current.x].prev.x >= 0) {
                    Direction current_dir = (Direction)i; // 現在の移動方向
                    Direction prev_dir = nodes[current.y][current.x].from_dir; // 前回の移動方向
                    
                    if (prev_dir == current_dir) {
                        // 同じ方向への連続移動（直線）の場合はコスト割引
                        move_cost = MOVE_COST_STRAIGHT;
                    } else {
                        // 方向転換の場合はペナルティを追加
                        move_cost = MOVE_COST_NORMAL + TURN_PENALTY;
                    }
                }
                
                // 新しい総コストを計算
                float new_dist = nodes[current.y][current.x].dist + move_cost;
                
                // より短い経路が見つかった場合は更新
                if (new_dist < nodes[next.y][next.x].dist) {
                    nodes[next.y][next.x].dist = new_dist;
                    nodes[next.y][next.x].prev = current;
                    nodes[next.y][next.x].from_dir = (Direction)i; // 移動方向を記録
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
    
    // 経路の方向変化を分析して表示
    printf("   経路の方向分析:\n");
    Direction prev_dir = DIR_UNKNOWN;
    int straight_count = 0;
    int turn_count = 0;
    
    for (i = 0; i < length - 1; i++) {
        Direction current_dir = get_direction(path[i], path[i+1]);
        
        if (prev_dir != DIR_UNKNOWN) {
            if (current_dir == prev_dir) {
                straight_count++;
            } else {
                turn_count++;
            }
        }
        
        prev_dir = current_dir;
    }
    
    printf("   - 直線移動: %d回\n", length - 1 - turn_count);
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
    Direction directions[MAZE_SIZE_Y][MAZE_SIZE_X] = {0}; // 各区画の移動方向
    
    // 経路上の区画をマーク
    for (int i = 0; i < path_length; i++) {
        is_path[path[i].y][path[i].x] = true;
        
        // 経路の方向を記録（スタート以外）
        if (i < path_length - 1) {
            directions[path[i].y][path[i].x] = get_direction(path[i], path[i+1]);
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
                Direction dir = directions[y][x];
                switch (dir) {
                    case DIR_NORTH: printf(" ↑ "); break;
                    case DIR_EAST:  printf(" → "); break;
                    case DIR_SOUTH: printf(" ↓ "); break;
                    case DIR_WEST:  printf(" ← "); break;
                    default:        printf(" * "); break;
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
    printf("=== マイクロマウス迷路ソルバー（直線優先版）===\n\n");
    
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
    
    // 直線優先ダイクストラ法での経路導出
    printf("4. 直線優先ダイクストラ法による経路導出\n");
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
        }
        printf("\n\n");
        
        // 経路付き迷路を表示
        printf("5. 経路付き迷路（方向表示）\n");
        print_maze_with_path(default_maze, start, goal, path, path_length);
        
        // メモリ解放
        free(path);
    }
    
    return 0;
}
