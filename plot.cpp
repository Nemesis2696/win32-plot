#include <windows.h>
#include <iterator>
#include <vector>
#include <cassert>

// 不使用 Win98 风格
#pragma comment(linker,"\"/manifestdependency:type='win32'  name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// === settings ===
    const int INIT_IDC = 1001; // 初始ID
    const int INIT_WIDTH = 500; // 初始宽度
    const int INIT_HEIGHT = 500; // 初始高度
    const int BUTTON_WIDTH = 40; // 按钮宽度
    const int BUTTON_HEIGHT = 40; // 按钮高度


// === 全局信息 ===
    RECT client_rect; // 客户区矩形
    RECT toolbar_rect; // 工具栏矩形
// === 按钮 ===

    // 窗口ID
    enum {
        // IDC_BUTTON_MOUSE = INIT_IDC,
        IDC_BUTTON_LINE = INIT_IDC,
        IDC_BUTTON_RECT
    };

    // 按钮名称
    const wchar_t* BUTTON_NAMES[] = {
        // L"mouse",
        L"line",
        L"rect"
    };

    const int BUTTON_COUNT = std::size(BUTTON_NAMES); // 按钮数量

    // 按钮状态 (-1表示未选中)
    int button_idc_checked = -1;

    // 按钮句柄列表
    HWND handles[BUTTON_COUNT];

    HWND get_handle_by_idc(int idc) {
        return handles[idc - INIT_IDC];
    }

    HBITMAP hbitmaps[BUTTON_COUNT] = { 
        // (HBITMAP)LoadImageW(NULL, L"icons\\mouse.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE),
        (HBITMAP)LoadImageW(NULL, L"icons\\line.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE),
        (HBITMAP)LoadImageW(NULL, L"icons\\rect.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE) 
    };
    HBITMAP get_bitmap_by_idc(int idc) {
        return hbitmaps[idc - INIT_IDC];
    }
    void check_button(HWND handle) {
        SendMessage(handle, BM_SETCHECK, BST_CHECKED, 0);
        InvalidateRect(handle, NULL, FALSE);
    }

    void uncheck_button(HWND handle) {
        SendMessage(handle, BM_SETCHECK, BST_UNCHECKED, 0);
        InvalidateRect(handle, NULL, FALSE);
    }

// === shapes ===
    // === line ===
        struct Line {
            int x1;
            int y1;
            int x2;
            int y2;
        };

        std::vector<Line> lines;

        void add_line(int x1, int y1, int x2, int y2) {
            // 画线
            lines.push_back({x1, y1, x2, y2});
        }
        // line按钮状态
        // 每当line按钮被选中时清零。反选时不动，可能是脏的。
        struct LineToolState {
            bool point1_set = false;
            int point1_x;
            int point1_y;
        } line_tool_state;

    // === rect ===
        struct Rect {
            int x1;
            int y1;
            int x2;
            int y2;
        };

        std::vector<Rect> rects;

        void add_rect(int x1, int y1, int x2, int y2) {
            rects.push_back({x1, y1, x2, y2});
        }

        struct RectToolState {
            bool point1_set = false;
            int point1_x;
            int point1_y;
        } rect_tool_state;
    // === 临时绘制中图形 ===
        enum class TemporaryShape {
            NONE,
            LINE,
            RECT
        };
        TemporaryShape temporary_shape = TemporaryShape::NONE;
        union {
            Line line;
            Rect rect;
        } temporary_shape_data;

// === functions ===
    
    bool inside_canvas(int x, int y) { // 是否在画布内
        return PtInRect(&client_rect, {x, y}) && !PtInRect(&toolbar_rect, {x, y});
    }

// 窗口处理函数（自定义，处理消息）
    LRESULT CALLBACK WndProc(HWND hWnd, UINT msgID, WPARAM wParam, LPARAM lParam) {

        // 关闭窗口
        switch (msgID) {
        case WM_COMMAND: {
            int wmID = LOWORD(wParam);
            int wmEvent = HIWORD(wParam);
            if (wmEvent == BN_CLICKED) { // 点击事件
                HWND handle = get_handle_by_idc(wmID);
                if (button_idc_checked == wmID) { // 若当前已被选中
                    // 反选自己
                    uncheck_button(handle);
                    button_idc_checked = -1;
                } else if (button_idc_checked == -1) { // 若当前无选中
                    // 选中自己
                    check_button(handle);
                    button_idc_checked = wmID;
                } else { // 若当前选中其他按钮
                    // 选中自己，取消选中其他按钮
                    check_button(handle);
                    uncheck_button(get_handle_by_idc(button_idc_checked));
                    button_idc_checked = wmID;
                }
                switch (wmID) {
                // case IDC_BUTTON_MOUSE:
                //     break;
                case IDC_BUTTON_LINE:
                    line_tool_state.point1_set = false;
                    break;
                case IDC_BUTTON_RECT:
                    rect_tool_state.point1_set = false;
                    break;
                }
                return 0;
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            int x = (short)LOWORD(lParam);
            int y = (short)HIWORD(lParam);
            if (button_idc_checked == IDC_BUTTON_LINE) {
                // 设置临时图形状态
                temporary_shape = TemporaryShape::LINE;
                temporary_shape_data.line.x1 = x;
                temporary_shape_data.line.y1 = y;
                temporary_shape_data.line.x2 = x;
                temporary_shape_data.line.y2 = y;
                //
                line_tool_state.point1_set = true;
                line_tool_state.point1_x = x;
                line_tool_state.point1_y = y;
                SetCapture(hWnd); // 订阅画布外的鼠标(松开)事件
            } else if (button_idc_checked == IDC_BUTTON_RECT) {
                // 设置临时图形状态
                temporary_shape = TemporaryShape::RECT;
                temporary_shape_data.rect.x1 = x;
                temporary_shape_data.rect.y1 = y;
                temporary_shape_data.rect.x2 = x;
                temporary_shape_data.rect.y2 = y;
                //
                rect_tool_state.point1_set = true;
                rect_tool_state.point1_x = x;
                rect_tool_state.point1_y = y;
                SetCapture(hWnd); // 订阅画布外的鼠标(松开)事件
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            int x = (short)LOWORD(lParam);
            int y = (short)HIWORD(lParam);
            if (button_idc_checked == IDC_BUTTON_LINE) {
                if (line_tool_state.point1_set) {
                    add_line(line_tool_state.point1_x, line_tool_state.point1_y, x, y);
                    temporary_shape = TemporaryShape::NONE;
                    line_tool_state.point1_set = false;
                    InvalidateRect(hWnd, NULL, FALSE);
                }
                ReleaseCapture(); // 取消订阅画布外的鼠标(松开)事件
            } else if (button_idc_checked == IDC_BUTTON_RECT) {
                if (rect_tool_state.point1_set) {
                    add_rect(rect_tool_state.point1_x, rect_tool_state.point1_y, x, y);
                    InvalidateRect(hWnd, NULL, FALSE);
                    rect_tool_state.point1_set = false;
                    temporary_shape = TemporaryShape::NONE;
                    InvalidateRect(hWnd, NULL, FALSE);
                }
                ReleaseCapture(); // 取消订阅画布外的鼠标(松开)事件
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            int x = (short)LOWORD(lParam);
            int y = (short)HIWORD(lParam);
            switch (temporary_shape) {
            case TemporaryShape::NONE:
                break;
            case TemporaryShape::LINE:
                temporary_shape_data.line.x2 = x;
                temporary_shape_data.line.y2 = y;
                InvalidateRect(hWnd, NULL, FALSE);
                break;
            case TemporaryShape::RECT:
                temporary_shape_data.rect.x2 = x;
                temporary_shape_data.rect.y2 = y;
                InvalidateRect(hWnd, NULL, FALSE);
                break;
            }
            return 0;
        }
        case WM_PAINT: { // 绘制画布
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            // 创建内存DC
            HDC hMemDC = CreateCompatibleDC(hdc);
            HBITMAP hMemBitmap = CreateCompatibleBitmap(hdc, client_rect.right - client_rect.left, client_rect.bottom - client_rect.top);
            HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemDC, hMemBitmap);
            FillRect(hMemDC, &ps.rcPaint, (HBRUSH)GetStockObject(WHITE_BRUSH));

            // 设置画刷
            HBRUSH hBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
            HBRUSH hOldBrush = (HBRUSH)SelectObject(hMemDC, hBrush);
            // 画线
            for (const auto& line : lines) {
                MoveToEx(hMemDC, line.x1, line.y1, NULL);
                LineTo(hMemDC, line.x2, line.y2);
            }
            // 画矩形
            for (const auto& rect : rects) {
                Rectangle(hMemDC, rect.x1, rect.y1, rect.x2, rect.y2);
            }
            // 画临时图形
            switch (temporary_shape) {
            case TemporaryShape::NONE:
                break;
            case TemporaryShape::LINE:
                MoveToEx(hMemDC, temporary_shape_data.line.x1, temporary_shape_data.line.y1, NULL);
                LineTo(hMemDC, temporary_shape_data.line.x2, temporary_shape_data.line.y2);
                break;
            case TemporaryShape::RECT:
                Rectangle(hMemDC, temporary_shape_data.rect.x1, temporary_shape_data.rect.y1, temporary_shape_data.rect.x2, temporary_shape_data.rect.y2);
                break;
            }
            // 绘制到屏幕
            BitBlt(hdc, ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top, hMemDC, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
            // 收尾
            SelectObject(hMemDC, hOldBrush);
            SelectObject(hMemDC, hOldBitmap);
            DeleteDC(hMemDC);
            DeleteObject(hMemBitmap);
            EndPaint(hWnd, &ps);
            return 0;
        }
        case WM_DRAWITEM: { // 绘制按钮

            DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
            HBITMAP hBitmap = get_bitmap_by_idc(dis->CtlID);
            HDC hdc = CreateCompatibleDC(dis->hDC);
            HBITMAP hOldBitmap = (HBITMAP)SelectObject(hdc, hBitmap);
            if (button_idc_checked == dis->CtlID) { // 被选中，需要高亮
                // 反色
                BitBlt(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right - dis->rcItem.left, dis->rcItem.bottom - dis->rcItem.top, hdc, 0, 0, SRCCOPY);
                PatBlt(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right - dis->rcItem.left, dis->rcItem.bottom - dis->rcItem.top, DSTINVERT);
            } else { // 未选中，正常绘制
                BitBlt(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right - dis->rcItem.left, dis->rcItem.bottom - dis->rcItem.top, hdc, 0, 0, SRCCOPY);
            }
            SelectObject(hdc, hOldBitmap);
            DeleteDC(hdc);
            return 0;
        }
        case WM_SIZE: { // 窗口大小改变
            int width = LOWORD(lParam);
            int height = HIWORD(lParam);
            GetClientRect(hWnd, &client_rect); // 更新客户区矩形
            int toolbar_left = (width - BUTTON_WIDTH * BUTTON_COUNT) / 2;
            // 更新工具栏矩形
            toolbar_rect.left = toolbar_left;
            toolbar_rect.top = 0;
            toolbar_rect.right = toolbar_left + BUTTON_WIDTH * BUTTON_COUNT;
            toolbar_rect.bottom = BUTTON_HEIGHT;
            // 调整按钮位置
            for (int i = 0; i < BUTTON_COUNT; i++) {
                int left_x = toolbar_left + i * BUTTON_WIDTH;
                MoveWindow(handles[i], left_x, 0, BUTTON_WIDTH, BUTTON_HEIGHT, TRUE);
            }
            return 0;
        }
        case WM_ERASEBKGND: {
            return 1; // 不擦除背景，避免闪烁
        }
        case WM_DESTROY:
            PostQuitMessage(0); // 可以使 GetMessage 函数返回 0 
            break;
        }
        return DefWindowProc(hWnd, msgID, wParam, lParam); // 默认窗口处理函数
    }

// 入口函数
    //int CALLBACK WinMain(HINSTANCE hIns, HINSTANCE hPreIns, LPSTR lpCmdShow, int nCmdShow) {  // 旧版本入口用这行
    int WINAPI wWinMain(HINSTANCE hIns, HINSTANCE hPreIns, PWSTR lpCmdLine, int nCmdShow){        // vs 2022 用的这行
        // 检查是否加载成功
        assert(hbitmaps[0] != NULL && "Failed to load line bitmap");
        assert(hbitmaps[1] != NULL && "Failed to load rect bitmap");

        // 注册窗口类
        WNDCLASS wc = { 0 };
        wc.cbClsExtra = 0;  // 窗口类的附加数据 buff 的大小
        wc.cbWndExtra = 0;  // 窗口的附加数据 buff 的大小
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);  // 绘制窗口背景的画刷句柄
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);  // 鼠标的句柄
        wc.hIcon = NULL;  // 窗口图标的句柄
        wc.hInstance = hIns;  // 当前模块的实例句柄
        wc.lpfnWndProc = WndProc;  // 窗口处理函数
        wc.lpszClassName = L"Main";  // 窗口类的名称
        wc.lpszMenuName = NULL;  // 窗口菜单的资源 ID 字符串
        wc.style = CS_HREDRAW | CS_VREDRAW;  // 窗口类的风格(CS_DBLCLICK|CS_NOCLOSE)

        // 将以上全部赋值全部写入操作系统
        RegisterClass(&wc);

        // 在内存中创建窗口
        HWND hWnd = CreateWindow(
            L"Main", // 窗口类型
            L"window", // 窗口名称
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, // 窗口风格
            100, 100, // 坐标
            INIT_WIDTH, INIT_HEIGHT, // 大小
            NULL, // 父窗口
            NULL, // 菜单
            hIns, // 实例句柄
            NULL // 附加数据
        );

        /* CreateWindowEx 是加强版函数
            多了一个dwExStyle: 窗口的扩展风格

            窗口创建的过程：

            1、根据窗口名称，到每一个窗口类中找到相应的窗口。
            2、如果找到，把 HINSTANCE （即 hIns）对比，如果相等，创建窗口。
            3、找不到，到应用程序全局窗口类中寻找，还没找到，到系统窗口类寻找
        */

        // 获取客户区大小
        GetClientRect(hWnd, &client_rect);

        // 创建按钮
        for (int i = 0; i < BUTTON_COUNT; i++) {
            HWND button = CreateWindow (                             
            L"BUTTON", // 窗口类型
            BUTTON_NAMES[i], // 窗口名称
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, // 窗口风格
            0, 0, // 坐标
            BUTTON_WIDTH, BUTTON_HEIGHT, // 大小
            hWnd, // 父窗口
            (HMENU)(UINT_PTR)(INIT_IDC + i), // 子窗口ID                
            hIns, // 实例句柄
            NULL); // 附加数据
            handles[i] = button;
        }

        // 显示窗口
        ShowWindow(hWnd, SW_SHOW);

        // 刷新窗口
        UpdateWindow(hWnd);

        // 消息循环
        MSG nMsg = { 0 };
        while (GetMessage(&nMsg, NULL, 0, 0)) {
            TranslateMessage(&nMsg);
            DispatchMessage(&nMsg); // 将窗口交给窗口处理函数来处理
        }

        return 0;
    }