/**
 * マイクロマウス迷路ソルバー（シンプル版）
 * 区画中心にノードを置く単純なダイクストラ法を実装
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
    DIR_MAX
} Direction;

// 方向ごとの座標オフセット
const int dx[DIR_MAX] = {0, 1, 0, -1}; // 北、東、南、西
const int dy[DIR_MAX] = {1, 0, -1, 0};

// 方向と壁情報ビットの対応
const int wall_bit[DIR_MAX] = {NORTH, EAST, SOUTH, WEST};

// ノード情報を表す構造体
typedef struct {
    float dist;        // スタートからの距離（コスト）
    bool visited;      // 訪問済みかどうか
    Position prev;     // 前のノードの座標
} Node;

// 迷路データは maze_config.h で定義されています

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

// ダイクストラ法による経路探索関数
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
                // 移動コストは単純に1とする
                float new_dist = nodes[current.y][current.x].dist + 1.0f;
                
                // より短い経路が見つかった場合は更新
                if (new_dist < nodes[next.y][next.x].dist) {
                    nodes[next.y][next.x].dist = new_dist;
                    nodes[next.y][next.x].prev = current;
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
    
    // 経路を返す
    return path;
}

// ダイクストラ法による経路探索関数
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
                // 移動コストは単純に1とする
                float new_dist = nodes[current.y][current.x].dist + 1.0f;
                
                // より短い経路が見つかった場合は更新
                if (new_dist < nodes[next.y][next.x].dist) {
                    nodes[next.y][next.x].dist = new_dist;
                    nodes[next.y][next.x].prev = current;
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
    
    // 経路を返す
    return path;
}

// 迷路の表示関数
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

// 設定ファイルからゴールエリアを取得する関数
GoalArea get_goal_area() {
    GoalArea goal;
    
    // maze_config.h で定義されたゴール座標を使用
    goal.top_left.x = GOAL_LEFT_X;
    goal.top_left.y = GOAL_LEFT_Y;
    goal.bottom_right.x = GOAL_RIGHT_X;
    goal.bottom_right.y = GOAL_RIGHT_Y;
    
    // スタートと重ならないようにチェック
    if (goal.top_left.x == 0 && goal.top_left.y == 0) {
        printf("警告: ゴールとスタートが重なっています。ゴール位置を調整します。\n");
        goal.top_left.x = 1;
        if (goal.bottom_right.x == 0) goal.bottom_right.x = 1;
    }
    
    // 迷路内に収まるか確認
    if (goal.bottom_right.x >= MAZE_SIZE_X) {
        goal.bottom_right.x = MAZE_SIZE_X - 1;
    }
    if (goal.bottom_right.y >= MAZE_SIZE_Y) {
        goal.bottom_right.y = MAZE_SIZE_Y - 1;
    }
    
    return goal;
}

// 経路を表示する関数
void print_path(Position* path, int path_length) {
    printf("対象経路（長さ: %d）: ", path_length);
    for (int i = 0; i < path_length; i++) {
        printf("(%d,%d)", path[i].x, path[i].y);
        if (i < path_length - 1) {
            printf(" -> ");
        }
    }
    printf("\n");
}

// 経路を含めて迷路を表示する関数
void print_maze_with_path(const uint8_t maze[MAZE_SIZE_Y][MAZE_SIZE_X], 
                          const GoalArea *goal, Position* path, int path_length) {
    // 経路上の区画を記録する配列
    bool is_path[MAZE_SIZE_Y][MAZE_SIZE_X] = {0};
    
    // 経路上の区画をマーク
    for (int i = 0; i < path_length; i++) {
        is_path[path[i].y][path[i].x] = true;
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
            if (y == 0 && x == 0) {
                printf(" S ");
            } else if (x >= goal->top_left.x && x <= goal->bottom_right.x && 
                      y >= goal->top_left.y && y <= goal->bottom_right.y) {
                // 指定されたゴールエリア内
                printf(" G ");
            } else if (is_path[y][x]) {
                // 経路上の区画
                printf(" * ");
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
    
    // 経路上の区画をマーク
    for (int i = 0; i < path_length; i++) {
        is_path[path[i].y][path[i].x] = true;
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
                // 経路上の区画
                printf(" * ");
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
    printf("=== マイクロマウス迷路ソルバー ===\n\n");
    
    // スタートとゴールの設定
    Position start = {0, 0};
    Position goal = {7, 7};
    
    printf("1. 基本情報\n");
    printf("   迷路サイズ: %d x %d\n", MAZE_SIZE_X, MAZE_SIZE_Y);
    printf("   スタート: (%d,%d)\n", start.x, start.y);
    printf("   ゴール: (%d,%d)\n\n", goal.x, goal.y);
    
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
    
    // ダイクストラ法での経路導出
    printf("4. ダイクストラ法による経路導出\n");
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
        printf("5. 経路付き迷路\n");
        print_maze_with_path(default_maze, start, goal, path, path_length);
        
        // メモリ解放
        free(path);
    }
    
    return 0;
}
