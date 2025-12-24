#include <graphics.h>
#include <conio.h>
#include <math.h>
#include <vector>
#include <string>
#include <iostream>

using namespace std;

// ================= 参数配置 =================
const int WIDTH = 800;
const int HEIGHT = 600;
const double FRICTION = 0.992;      // 摩擦系数 (越小停得越快)
const double BALL_RADIUS = 15.0;
const double HOLE_RADIUS = 25.0;    // 袋口半径
const double MAX_POWER = 25.0;      // 最大击球力度

// ================= 数据结构 =================
struct Vector2 {
    double x, y;
};

struct Ball {
    int id;             // 0为母球，其他为目标球
    double x, y;
    double vx, vy;
    COLORREF color;
    bool active;        // 是否在桌面上
};

// ================= 全局变量 =================
vector<Ball> balls;
bool isGameRunning = false;
bool isPaused = false;
bool isCharging = false;    // 是否正在蓄力
double currentPower = 0.0;  // 当前力度
double powerDir = 0.5;      // 力度变化方向

// 定义袋口位置 (6个)
Vector2 holes[6] = {
    {0, 0}, {WIDTH / 2, 0}, {WIDTH, 0},
    {0, HEIGHT}, {WIDTH / 2, HEIGHT}, {WIDTH, HEIGHT}
};

// ================= 辅助函数 =================
double dist(double x1, double y1, double x2, double y2) {
    return sqrt(pow(x1 - x2, 2) + pow(y1 - y2, 2));
}

// 初始化球
void initBalls() {
    balls.clear();
    // 母球 (白球)
    balls.push_back({ 0, 200, HEIGHT / 2.0, 0, 0, WHITE, true });

    // 摆球 (三角形)
    int id = 1;
    double startX = 550;
    double startY = HEIGHT / 2.0;
    for (int r = 0; r < 5; r++) {
        for (int c = 0; c <= r; c++) {
            double bx = startX + r * (BALL_RADIUS * 2 + 1);
            double by = startY - r * BALL_RADIUS + c * (BALL_RADIUS * 2 + 1);
            // 简单的彩球颜色
            COLORREF cVal = HSVtoRGB((id * 40) % 360, 1, 1);
            if (id == 8) cVal = BLACK; // 黑8
            balls.push_back({ id++, bx, by, 0, 0, cVal, true });
        }
    }
}

// 处理球与球的碰撞 (核心物理)
void resolveCollisions() {
    for (size_t i = 0; i < balls.size(); i++) {
        for (size_t j = i + 1; j < balls.size(); j++) {
            if (!balls[i].active || !balls[j].active) continue;

            double dx = balls[j].x - balls[i].x;
            double dy = balls[j].y - balls[i].y;
            double distance = sqrt(dx * dx + dy * dy);

            if (distance < BALL_RADIUS * 2) {
                // 1. 物理计算：弹性碰撞
                double nx = dx / distance; // 法向量
                double ny = dy / distance;

                // 相对速度在法线上的投影
                double dvx = balls[j].vx - balls[i].vx;
                double dvy = balls[j].vy - balls[i].vy;
                double p = dvx * nx + dvy * ny;

                if (p < 0) { // 只有相向运动时才碰撞
                    balls[i].vx += p * nx;
                    balls[i].vy += p * ny;
                    balls[j].vx -= p * nx;
                    balls[j].vy -= p * ny;
                }

                // 2. 防重叠处理 (将两个球推开，防止粘连)
                double overlap = (BALL_RADIUS * 2 - distance) / 2.0;
                balls[i].x -= overlap * nx;
                balls[i].y -= overlap * ny;
                balls[j].x += overlap * nx;
                balls[j].y += overlap * ny;
            }
        }
    }
}

// 更新物理状态
void updatePhysics() {
    bool allStopped = true;

    for (auto& b : balls) {
        if (!b.active) continue;

        // 移动
        b.x += b.vx;
        b.y += b.vy;

        // 摩擦力
        b.vx *= FRICTION;
        b.vy *= FRICTION;
        if (abs(b.vx) < 0.05) b.vx = 0;
        if (abs(b.vy) < 0.05) b.vy = 0;

        // 墙壁碰撞
        if (b.x < BALL_RADIUS) { b.x = BALL_RADIUS; b.vx = -b.vx * 0.8; }
        if (b.x > WIDTH - BALL_RADIUS) { b.x = WIDTH - BALL_RADIUS; b.vx = -b.vx * 0.8; }
        if (b.y < BALL_RADIUS) { b.y = BALL_RADIUS; b.vy = -b.vy * 0.8; }
        if (b.y > HEIGHT - BALL_RADIUS) { b.y = HEIGHT - BALL_RADIUS; b.vy = -b.vy * 0.8; }

        // 进球检测
        for (int i = 0; i < 6; i++) {
            if (dist(b.x, b.y, holes[i].x, holes[i].y) < HOLE_RADIUS) {
                b.active = false; // 进球
                b.vx = 0; b.vy = 0;
                if (b.id == 0) {
                    // 母球进袋，简单的惩罚重置
                    b.x = 200; b.y = HEIGHT / 2.0;
                    b.active = true;
                    b.vx = 0; b.vy = 0;
                }
            }
        }
    }
    resolveCollisions();
}

// 绘制函数
void drawGame(MOUSEMSG m) {
    cleardevice();

    // 1. 绘制球桌
    setfillcolor(RGB(34, 139, 34)); // 森林绿
    fillrectangle(0, 0, WIDTH, HEIGHT);

    // 2. 绘制袋口
    setfillcolor(BLACK);
    for (int i = 0; i < 6; i++) {
        fillcircle((int)holes[i].x, (int)holes[i].y, (int)HOLE_RADIUS);
    }

    // 3. 绘制球
    setlinecolor(BLACK);
    setlinestyle(PS_SOLID, 1);
    for (const auto& b : balls) {
        if (!b.active) continue;
        setfillcolor(b.color);
        fillcircle((int)b.x, (int)b.y, (int)BALL_RADIUS);

        // 绘制编号
        if (b.id != 0) {
            TCHAR s[5];
            _stprintf_s(s, _T("%d"), b.id);
            setbkmode(TRANSPARENT);
            if (b.id == 8) settextcolor(WHITE);
            else settextcolor(BLACK);
            // 简单居中
            outtextxy((int)b.x - 5, (int)b.y - 8, s);
        }
    }

    // 4. 绘制球杆瞄准线 (仅当母球静止时)
    bool isStill = (abs(balls[0].vx) < 0.1 && abs(balls[0].vy) < 0.1);
    if (balls[0].active && isStill && !isPaused) {
        setlinestyle(PS_DASH, 2);
        setlinecolor(WHITE);
        line((int)balls[0].x, (int)balls[0].y, m.x, m.y);

        // 如果正在蓄力，绘制力度条
        if (isCharging) {
            setlinestyle(PS_SOLID, 2);
            setfillcolor(RGB(255, (int)(255 * (1 - currentPower / MAX_POWER)), 0));
            // 在鼠标旁边画力度条
            fillrectangle(m.x + 10, m.y - 20, m.x + 10 + (int)(currentPower * 5), m.y - 10);

            TCHAR pStr[20];
            _stprintf_s(pStr, _T("Power"));
            settextcolor(WHITE);
            outtextxy(m.x + 10, m.y - 40, pStr);
        }
    }

    // 5. 绘制 UI 按钮 (简单的文本框代替)
    setbkmode(OPAQUE);
    setfillcolor(LIGHTGRAY);
    settextcolor(BLACK);

    // 暂停按钮
    fillrectangle(WIDTH - 80, 10, WIDTH - 10, 40);
    outtextxy(WIDTH - 70, 15, _T("暂停(P)"));

    // 退出按钮
    fillrectangle(WIDTH - 80, 50, WIDTH - 10, 80);
    outtextxy(WIDTH - 70, 55, _T("退出(ESC)"));

    if (isPaused) {
        settextcolor(RED);
        settextstyle(40, 0, _T("微软雅黑"));
        setbkmode(TRANSPARENT);
        outtextxy(WIDTH / 2 - 100, HEIGHT / 2 - 20, _T("游戏暂停"));
        settextstyle(16, 0, _T("System")); // 恢复字体
    }

    FlushBatchDraw();
}

// 绘制开始菜单
void drawMenu() {
    cleardevice();
    settextstyle(50, 0, _T("微软雅黑"));
    outtextxy(WIDTH / 2 - 150, 150, _T("EasyX 台球模拟"));

    // 开始按钮区域
    setfillcolor(RGB(0, 120, 215));
    fillrectangle(WIDTH / 2 - 80, 300, WIDTH / 2 + 80, 360);
    settextstyle(30, 0, _T("微软雅黑"));
    setbkmode(TRANSPARENT);
    settextcolor(WHITE);
    outtextxy(WIDTH / 2 - 60, 310, _T("开始游戏"));

    // 退出提示
    settextstyle(20, 0, _T("宋体"));
    outtextxy(WIDTH / 2 - 100, 450, _T("按鼠标左键点击按钮开始"));

    FlushBatchDraw();
}

int main() {
    initgraph(WIDTH, HEIGHT);
    BeginBatchDraw(); // 开启双缓冲，防止闪烁

    // 菜单循环
    bool inMenu = true;
    while (inMenu) {
        drawMenu();
        if (MouseHit()) {
            MOUSEMSG m = GetMouseMsg();
            if (m.uMsg == WM_LBUTTONDOWN) {
                // 检查是否点击开始按钮区域
                if (m.x > WIDTH / 2 - 80 && m.x < WIDTH / 2 + 80 &&
                    m.y > 300 && m.y < 360) {
                    inMenu = false;
                    isGameRunning = true;
                    initBalls();
                }
            }
        }
        Sleep(10);
    }

    // 游戏主循环
    while (isGameRunning) {
        MOUSEMSG m = { 0 };
        // 处理鼠标输入 (非阻塞)
        while (MouseHit()) {
            m = GetMouseMsg();

            if (m.uMsg == WM_LBUTTONDOWN) {
                // UI 点击检测
                if (m.x > WIDTH - 80 && m.x < WIDTH - 10 && m.y > 50 && m.y < 80) isGameRunning = false; // 退出
                if (m.x > WIDTH - 80 && m.x < WIDTH - 10 && m.y > 10 && m.y < 40) isPaused = !isPaused; // 暂停

                // 击球逻辑：开始蓄力
                if (!isPaused && balls[0].active && abs(balls[0].vx) < 0.1 && abs(balls[0].vy) < 0.1) {
                    isCharging = true;
                    currentPower = 0;
                    powerDir = 0.5;
                }
            }
            else if (m.uMsg == WM_LBUTTONUP) {
                // 击球逻辑：发射
                if (isCharging) {
                    isCharging = false;
                    double dx = m.x - balls[0].x;
                    double dy = m.y - balls[0].y;
                    double len = sqrt(dx * dx + dy * dy);
                    if (len != 0) {
                        balls[0].vx = (dx / len) * currentPower;
                        balls[0].vy = (dy / len) * currentPower;
                    }
                }
            }
        }

        // 键盘快捷键
        if (_kbhit()) {
            char key = _getch();
            if (key == 27) isGameRunning = false; // ESC 退出
            if (key == 'p' || key == 'P') isPaused = !isPaused;
        }

        // 逻辑更新
        if (!isPaused) {
            updatePhysics();

            // 力度循环逻辑
            if (isCharging) {
                currentPower += powerDir;
                if (currentPower >= MAX_POWER || currentPower <= 0) {
                    powerDir = -powerDir; // 反向
                }
            }
        }

        // 绘图
        // 如果没有鼠标消息，我们需要获取当前鼠标位置用于绘图
        POINT p; GetCursorPos(&p); ScreenToClient(GetHWnd(), &p);
        MOUSEMSG currentM; currentM.x = p.x; currentM.y = p.y;

        drawGame(currentM);
        Sleep(10); // 控制帧率
    }

    EndBatchDraw();
    closegraph();
    return 0;
}