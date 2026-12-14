// ELanguageWPF 3 - 原生支持库公共定义
//
// 本文件是重写后的唯一协议头：原生组件、CLR 桥、测试工具都只依赖这里。
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <oleauto.h>

#ifndef _T
#define _T(x) x
#endif

#include "lib2.h"

#ifndef __GBK_LANG_VER
#define __GBK_LANG_VER 1
#endif

// 属性数据块。旧工程按长度兼容读取（v1-v11），新字段取默认值。
#define ELWP_MAGIC        0x50574C45u   // 'ELWP'
#define ELWP_BLOB_VERSION 62

// 新系列的构建号：与旧 23 明确区分，避免 IDE 复用旧库信息缓存。
#define ELWP_BUILD        252

#define ELWP_MAX_UNITS    1024
#define ELWP_CLASS_NAME   "ELanguageWPF.Unit.3"

enum ELWP_KIND
{
    K_WINDOW = 0,
    K_PANEL  = 1,
    K_BUTTON = 2,
    K_MENU   = 3,
    // M1.5 布局组件
    K_GRID   = 4,
    K_STACK  = 5,
    K_DOCK   = 6,
    K_WRAP   = 7,
    K_CANVAS = 8,
    K_BORDER = 9,
    K_SCROLL = 10,
    K_GROUP  = 11,
    K_TABS   = 12,
    K_EXPAND = 13,
    K_SPLIT  = 14,
    K_POPUP  = 15,
    K_LABEL  = 16,
    K_EDIT   = 17,
    K_PASSWORD = 18,
    K_RICHTEXT = 19,
    K_CHECK = 20,
    K_RADIO = 21,
    K_TOGGLE = 22,
    K_COMBO = 23,
    K_NUMBER = 24,
    K_SLIDER = 25,
    K_PROGRESS = 26,
    K_IMAGE = 27,
    K_LINK = 28,
    K_TIP = 29,
    K_SEPARATOR = 30,
    K_DATE = 31,
    K_CALENDAR = 32,
    K_COLORPICKER = 33,
    K_LOADING = 34,
    K_LISTBOX = 35,
    K_LISTVIEW = 36,
    K_TABLE = 37,
    K_TREE = 38,
    K_DATATOOL = 39,
    K_PAGER = 40,
    K_DATASET = 41,
    K_STATUS = 42,
    K_NOTIFY = 43,
    K_TRAY = 44,
    K_TOOLBAR = 45,
    K_SHAPE = 46,
    K_MEDIA = 47,
    K_WEB = 48,
    K_DRAW = 49,
    K_CHART = 50,
    K_ANIM = 51,
    K_TRANS = 52,
    K_FLASH = 53,
    K_FLASH_PLAYER = 54,
    K_RECV = 55,
    K_SEND = 56,
    K_PROXY = 57
};

// 跨层属性号（与托管侧一致，已发布不再改动）
enum ELWP_PROP
{
    P_TITLE          = 1,
    P_BG             = 2,
    P_FG             = 3,
    P_RADIUS         = 4,
    P_TEXT           = 5,
    P_ENABLED        = 6,
    P_BORDERLESS     = 7,
    P_BORDER         = 8,
    P_PADDING        = 9,
    P_FONTSIZE       = 10,
    P_HIDE_HOST      = 11,
    P_EFFECT         = 12,
    P_EFFECT_COLOR   = 13,
    P_EFFECT_BLUR    = 14,
    P_EFFECT_DEPTH   = 15,
    P_EFFECT_DIR     = 16,
    P_EFFECT_OPACITY = 17,
    P_ANIMATE        = 18,
    P_MENU_ITEMS     = 19,
    P_MENU_FONT      = 20,
    P_MENU_BG        = 21,
    P_MENU_FG        = 22,
    P_MENU_RADIUS    = 23,
    // v3：底图 / 窗口控制
    P_IMAGE          = 24,   // PNG 底图路径（窗口/容器/按钮）
    P_IMAGE_MODE     = 25,   // 0 填充 / 1 适应 / 2 居中
    P_MOVABLE        = 26,   // 窗口可拖动
    P_BTN_MIN        = 27,   // 显示最小化按钮
    P_BTN_MAX        = 28,   // 显示最大化按钮
    P_BTN_CLOSE      = 29,   // 显示关闭按钮
    P_DPI_SCALE      = 30,   // 跟随 DPI 缩放
    // v4：菜单栏布局 / 底图 / 半透明磨砂
    P_MENU_ORIENT    = 31,   // 0 水平 / 1 垂直
    P_MENU_IMAGE     = 32,   // 菜单栏 PNG 底图
    P_MENU_IMAGE_MODE= 33,   // 0 填充 / 1 适应 / 2 铺满
    P_MENU_OPACITY   = 34,   // 背景不透明度 0-100
    P_MENU_BLUR      = 35,   // 磨砂（背景模糊）
    P_MENU_IN_TITLE  = 36,   // 菜单置入 WPF 窗口标题栏
    P_FROST_SCOPE    = 37,   // 已废弃（build 162 起合并到「实体区域」；仅用于旧属性块迁移）
    P_MENU_ALIGN     = 38,   // 0 靠左 / 1 居中 / 2 靠右
    // v5：字体 / 文本对齐
    P_FONT_NAME      = 39,
    P_FONT_BOLD      = 40,
    P_FONT_ITALIC    = 41,
    P_FONT_UNDERLINE = 42,
    P_TEXT_ALIGN     = 43,
    P_TEXT_VALIGN    = 44,
    // v6：布局组件（容器属性 + 子组件的布局附加属性）
    P_GRID_COLS      = 45,   // 列定义文本，如 "1*,2*,100"
    P_GRID_ROWS      = 46,   // 行定义文本；空 = 按子组件自动
    P_GRID_GAP_X     = 47,   // 列间距
    P_GRID_GAP_Y     = 48,   // 行间距
    P_STACK_ORIENT   = 49,   // 0 垂直 / 1 水平
    P_STACK_SPACING  = 50,   // 子组件间距
    P_STACK_STRETCH  = 51,   // 拉伸到容器宽度/高度
    P_WRAP_ORIENT    = 52,   // 0 垂直 / 1 水平
    P_WRAP_GAP_X     = 53,   // 水平间距
    P_WRAP_GAP_Y     = 54,   // 垂直间距（换行行距）
    P_DOCK_EDGE      = 55,   // 子组件：0 填充 / 1 左 / 2 上 / 3 右 / 4 下
    P_GRID_ROW       = 56,   // 子组件：行（-1 自动）
    P_GRID_COL       = 57,   // 子组件：列（-1 自动）
    P_GRID_ROWSPAN   = 58,   // 子组件：跨行
    P_GRID_COLSPAN   = 59,   // 子组件：跨列
    P_TAB_INDEX      = 60,   // 标签页：当前页
    P_EXPANDED       = 61,   // 展开面板：是否展开
    P_TAB_ITEMS      = 62,   // 标签页：标签文本（每行一个）
    P_PAGE           = 63,   // 子组件：所属标签页（0 基）
    P_TAB_HEADER_POS = 64,   // 表头方向 0 上/1 下/2 左/3 右
    P_TAB_TEXT_VERT  = 65,   // 表头文字 0 横/1 竖
    P_TAB_HIDE_HEAD  = 66,   // 隐藏表头
    P_TAB_HEADER_BG  = 67,   // 表头背景色
    P_TAB_HEADER_SEL = 68,   // 表头选中色
    P_TAB_HEADER_FG  = 69,   // 表头文字色
    P_TAB_HEADER_IMG = 70,   // 表头底图
    P_TAB_PAGE_BG    = 71,   // 标签页底色
    P_TAB_DEF_COLORS = 72,   // 使用默认配色
    P_TAB_HEADER_W   = 73,   // 表头宽度（0=自动）
    P_TAB_HEADER_H   = 74,   // 表头高度（0=自动）
    P_TAB_MANAGE     = 75,   // 管理标签页（设为真弹出窗口）
    P_TAB_NAV        = 76,   // 显示表头翻页按钮
    P_TRANSPARENT_BG = 81,   // 标签：透明背景
    P_LABEL_BORDERLESS = 82, // 标签/编辑框：无边框
    P_BORDER_WIDTH     = 83, // 标签/编辑框：边框粗细
    P_LABEL_FROST      = 84, // 标签：磨砂
    P_FROST_BLUR       = 85, // 标签：磨砂模糊半径
    // v12：编辑框
    P_EDIT_HINT        = 86, // 编辑框：提示文字（空文本时显示）
    P_EDIT_MULTILINE   = 87, // 编辑框：多行
    P_EDIT_READONLY    = 88, // 编辑框：只读
    P_EDIT_MAXLEN      = 89, // 编辑框：最大字符数（0 = 不限）
    // v13：密码框
    P_PWD_CHAR         = 90, // 密码框：掩码字符
    // v14：复选框
    P_CHECKED          = 91, // 复选框：选中状态
    // v15：单选按钮
    P_RADIO_GROUP      = 92, // 单选按钮：组名（WPF 用）

    // 虚拟属性：成员命令转发到托管，不进入属性块
    P_APPEND_TEXT      = 93, // 加入文本
    P_APPEND_RTF       = 94, // 加入 RTF
    P_SET_RTF          = 95, // 置 RTF
    P_APPEND_IMAGE     = 96, // 加入图片
    P_CLEAR            = 97, // 清空
    P_CHECKED_BG       = 98, // 切换按钮：选中背景色
    P_CHECKED_FG       = 99, // 切换按钮：选中前景色
    P_EXPORT_TEXT      = 100,
    P_IMPORT_TEXT      = 101,
    P_EXPORT_RTF       = 102,
    P_IMPORT_RTF       = 103,
    P_SEL_INDEX        = 104,
    P_COMBO_ITEMS      = 105,
    P_EDITABLE         = 106,
    P_COMBO_ADD        = 107,
    P_COMBO_CLEAR      = 108,
    P_COMBO_SET        = 109,
    P_COMBO_INSERT     = 110,
    P_COMBO_REMOVE     = 111,
    P_NUMBER_VALUE     = 112,
    P_NUMBER_MIN       = 113,
    P_NUMBER_MAX       = 114,
    P_NUMBER_STEP      = 115,
    P_NUMBER_DECIMALS  = 116,
    P_SLIDER_MIN       = 117,
    P_SLIDER_MAX       = 118,
    P_SLIDER_VALUE     = 119,
    P_SLIDER_STEP      = 120,
    P_SLIDER_ORIENT    = 121,
    P_SLIDER_SHOWVALUE = 122,
    P_PROGRESS_MIN     = 123,
    P_PROGRESS_MAX     = 124,
    P_PROGRESS_VALUE   = 125,
    P_PROGRESS_ORIENT  = 126,
    P_PROGRESS_SHOWTEXT= 127,
    P_PROGRESS_INDETERMINATE = 128,
    P_PROGRESS_SYSTEMSTYLE   = 129,
    P_PROGRESS_BGIMAGE = 130,
    P_PROGRESS_FILLIMAGE = 131,
    P_PROGRESS_THUMBIMAGE = 132,
    P_PROGRESS_IMAGEMODE = 133,
    P_IMAGE_SOURCE    = 134,
    P_IMAGE_ANIM      = 136,
    P_LINK_TEXT       = 137,
    P_LINK_URL        = 138,
    P_LINK_VISITED    = 139,
    P_LINK_HOVER      = 140,
    P_TIP_TEXT        = 141,
    P_TIP_AUTOHIDE    = 142,
    P_TIP_VISIBLE     = 143,
    P_SEP_ORIENT      = 144,
    P_SEP_THICKNESS   = 145,
    P_SEP_COLOR       = 146,
    P_DATE_TEXT       = 147,
    P_DATE_FORMAT     = 148,
    P_DATE_MIN        = 149,
    P_DATE_MAX        = 150,
    P_DATE_SHOWWEEK   = 151,
    P_DATE_EDITABLE   = 152,
    P_DATE_OPEN       = 153,
    // v28：日历
    P_CAL_DATE        = 154,
    P_CAL_MIN         = 155,
    P_CAL_MAX         = 156,
    P_CAL_SHOWWEEK    = 157,
    P_CAL_SHOWTODAY   = 158,
    P_CAL_MODE        = 159,
    // v29：颜色选择器
    P_COLOR_VALUE     = 160,
    P_COLOR_ALPHA     = 161,
    P_COLOR_SHOWALPHA = 162,
    P_COLOR_PRESETS   = 163,
    P_COLOR_OPEN      = 164,   // 虚拟属性：打开调色板
    P_COLOR_PANEL     = 165,   // 面板模式：整块面板直接显示在组件里
    // v31：窗口实体区域
    P_SOLID_REGION    = 166,   // 内容区不参与磨砂，只磨标题栏/边框
    // v32：实体区域圆角
    P_SOLID_RADIUS    = 167,   // -1=跟随窗口圆角，0=直角
    // v34：窗口标题栏图标
    P_ICON            = 168,
    // v35：等待动画
    P_SPIN_STYLE      = 169,   // 0 环形 / 1 圆点 / 2 脉冲
    P_SPIN_WIDTH      = 170,   // 线宽
    P_SPIN_RADIUS     = 171,   // 半径（0=自动）
    P_SPIN_SPEED      = 172,   // 旋转速度（度/秒）
    P_SPIN_AUTO       = 173,   // 自动播放
    P_SPIN_PLAYING    = 174,   // 运行状态（命令/托管同步）
    // v36：列表框
    P_LIST_ITEMS      = 175,
    P_LIST_SELECTED   = 176,
    P_LIST_MULTI      = 177,
    P_LIST_SCROLL     = 178,
    // v37：列表视图
    P_VIEW_COLUMNS    = 179,
    P_VIEW_MODE       = 180,
    P_VIEW_IMPORT     = 181,
    P_TABLE_ALT_BG    = 182,
    P_TABLE_FILTER    = 183,
    P_TABLE_EDITABLE  = 184,
    P_TABLE_ROWNO     = 185,
    P_PAGER_MODE      = 186,
    P_PAGER_PAGE      = 187,
    P_PAGER_SIZE      = 188,
    P_PAGER_TOTAL     = 189,
    P_PAGER_PAGES     = 190,
    // v41：数据绑定（C07）
    P_BIND_SOURCE       = 191,   // 数据集合句柄（运行期）
    P_BIND_SOURCE_ID    = 192,   // 数据集合组件 ID（设计期/同一窗体内）
    P_BIND_AUTO_COLUMNS = 193,   // 绑定后自动套用数据集合的列定义
    P_BIND_AUTO_REFRESH = 194,   // 数据集合变化时自动刷新
    P_BIND_PAGER        = 195,   // 分页条句柄（运行期）
    P_BIND_PAGER_ID     = 196,   // 分页条组件 ID（设计期/同一窗体内）
    // v42：右键菜单（D03，复用 WPF菜单）
    P_MENU_MODE         = 197,   // 0 菜单栏 / 1 右键菜单
    P_CONTEXT_TARGET    = 198,   // 目标组件句柄（运行期）
    P_CONTEXT_TARGET_ID = 199,   // 目标组件 ID（设计期/同一窗体内）
    P_CONTEXT_OPEN      = 200,   // 虚拟属性：立即弹出右键菜单
    // v43：状态栏（D05）
    P_STATUS_RIGHT      = 201,   // 状态栏右侧文本
    // v44：通知条（D10）
    P_NOTIFY_TYPE       = 202,   // 0 信息 / 1 成功 / 2 警告 / 3 错误
    P_NOTIFY_ICON       = 203,   // 图标路径（可选）
    P_NOTIFY_CLOSABLE   = 204,   // 显示关闭按钮
    P_NOTIFY_AUTOCLOSE  = 205,   // 自动关闭毫秒（0=不自动）
    // v45：托盘图标（D09）
    P_TRAY_ICON         = 206,   // 图标文件（ICO/BMP）
    P_TRAY_TIP          = 207,   // 提示文字
    P_TRAY_MENU         = 208,   // 右键菜单项（一行一个）
    P_TRAY_VISIBLE      = 209,   // 是否显示托盘图标
    // v46：工具栏（D04）
    P_TOOL_ICON_SIZE    = 210,   // 图标像素（16/24/32）
    P_TOOL_SHOWTEXT     = 211,   // 是否显示文字
    P_TOOL_ORIENT       = 212,   // 0 水平 / 1 垂直
    P_TOOL_SPACING      = 213,   // 项目间距
    // v47：形状（E02）
    P_SHAPE_TYPE        = 214,   // 0 矩形 / 1 椭圆 / 2 线 / 3 路径
    P_SHAPE_FILL        = 215,   // 填充色
    P_SHAPE_STROKE      = 216,   // 线条色
    P_SHAPE_STROKE_W    = 217,   // 线宽
    P_SHAPE_PATH        = 218,   // 路径数据（WPF Path mini-language）
    P_SHAPE_LINE_DIR    = 219,   // 线方向 0 水平 / 1 垂直 / 2 斜线
    P_SHAPE_OPACITY     = 220,   // 填充不透明度 0-100
    // v48：媒体播放器（E01）
    P_MEDIA_FILE        = 221,
    P_MEDIA_AUTOPLAY    = 222,
    P_MEDIA_LOOP        = 223,
    P_MEDIA_MUTE        = 224,
    P_MEDIA_VOLUME      = 225,
    P_MEDIA_CONTROLS    = 226,
    P_MEDIA_FRAMEMODE   = 227,
    P_MEDIA_STRETCH     = 228,
    P_MEDIA_TIME        = 229,
    P_MEDIA_FRAME       = 230,
    P_MEDIA_DURATION    = 231,
    P_MEDIA_FRAMES      = 232,
    P_MEDIA_TRANSPARENT = 233,
    // v49：网页浏览（E04）
    P_WEB_URL           = 234,
    P_WEB_DEVTOOLS      = 235,
    P_WEB_USERDATA      = 236,
    P_WEB_CAPTURE       = 237,
    P_WEB_FILTER        = 238,
    P_WEB_REDIRECT      = 239,
    P_WEB_INTERCEPT     = 240,
    P_WEB_INJECT        = 241,
    P_WIN_TRANSPARENT   = 242,   // 窗口透明（圆角/阴影/磨砂需要开）
    P_WEB_RADIUS        = 243,   // 网页显示区圆角（像素，0 = 直角）
    // v52：绘图板（E03）
    P_DRAW_PEN          = 244,   // 画笔颜色
    P_DRAW_WIDTH        = 245,   // 画笔粗细
    P_DRAW_MODE         = 246,   // 0 画笔 / 1 橡皮 / 2 选择
    P_DRAW_READONLY     = 247,   // 只读
    // v53：图表（E05）
    P_CHART_TYPE        = 248,   // 0 折线 / 1 柱状 / 2 饼图
    P_CHART_DATA        = 249,   // 数据文本：一行一个“标签,数值”
    P_CHART_TITLE       = 250,   // 图表标题
    P_CHART_LEGEND      = 251,   // 显示图例
    P_CHART_VALUES      = 252,   // 显示数值
    P_CHART_GRID        = 253,   // 显示网格
    P_CHART_COLOR1      = 254,   // 主色
    P_CHART_COLOR2      = 255,   // 次色
    P_CHART_COLOR3      = 256,   // 第三色
    // v54：动画控制器（E06）
    P_ANIM_TARGET       = 257,   // 目标组件句柄
    P_ANIM_PROP         = 258,   // 0 透明度 / 1 左边 / 2 顶边 / 3 宽度 / 4 高度 / 5 旋转 / 6 缩放X / 7 缩放Y
    P_ANIM_FROM         = 259,   // 起始值
    P_ANIM_TO           = 260,   // 结束值
    P_ANIM_DURATION     = 261,   // 时长 ms
    P_ANIM_DELAY        = 262,   // 延迟 ms
    P_ANIM_EASING       = 263,   // 0 线性 / 1 缓入 / 2 缓出 / 3 缓入缓出 / 4 回弹
    P_ANIM_LOOP         = 264,   // 循环
    P_ANIM_AUTOREVERSE  = 265,   // 自动反向
    P_ANIM_AUTOSTART    = 266,   // 自动开始
    // v55：变换控制器（E07）
    P_TRANS_TARGET      = 267,   // 目标组件句柄
    P_TRANS_ROTATE      = 268,   // 旋转角度
    P_TRANS_SCALEX      = 269,   // 缩放 X
    P_TRANS_SCALEY      = 270,   // 缩放 Y
    P_TRANS_TRANSLATEX  = 271,   // 平移 X
    P_TRANS_TRANSLATEY  = 272,   // 平移 Y
    P_TRANS_SKEWX       = 273,   // 倾斜 X
    P_TRANS_SKEWY       = 274,   // 倾斜 Y
    P_TRANS_ORIGINX     = 275,   // 中心 X（0-1）
    P_TRANS_ORIGINY     = 276,   // 中心 Y（0-1）
    P_TRANS_AUTOAPPLY   = 277,   // 自动应用
    // v56：Flash 浏览器（独立于 WPF网页）
    P_FLASH_URL         = 278,   // SWF / 网页地址
    P_FLASH_ENGINE      = 279,   // 0 自动 / 1 Ruffle / 2 IE Flash
    P_FLASH_AUTOPLAY    = 280,
    P_FLASH_LOOP        = 281,
    P_FLASH_SCALE       = 282,   // 0 显示全部 / 1 无边框 / 2 精确 / 3 原始
    P_FLASH_CONTROLS    = 283,
    P_FLASH_MUTE        = 284,
    P_FLASH_FULLSCREEN  = 285,
    P_FLASH_RUFFLE_DIR  = 286,   // 空=Core.dll 同目录 ruffle
    P_FLASH_VARS        = 287,   // FlashVars，a=1&b=2
    P_FLASH_REDIRECT    = 288,   // 重定向规则：原URL|新URL，一行一个
    P_FLASH_MENU        = 289,   // 允许右键/Flash 菜单
    // v58：WPF_Flash 的 Adobe Flash 属性
    P_FLASH_MOVIE_DATA  = 290,   // 影片数据（MovieData）
    P_FLASH_SCRIPT_ACCESS = 291, // 脚本访问（AllowScriptAccess）
    P_FLASH_SW_REMOTE   = 292,   // 远程数据（SWRemote）
    P_FLASH_EMBED_MOVIE = 293,   // 嵌入影片（EmbedMovie）
    P_FLASH_DEVICE_FONT = 294,   // 设备字体（DeviceFont）
    P_FLASH_BASE        = 295,   // 基础路径（Base）
    P_FLASH_SALIGN      = 296,   // 舞台对齐（SAlign）
    P_FLASH_WMODE       = 297,   // 窗口模式（WMode）
    P_FLASH_ALIGN_MODE  = 298,   // 对齐模式（AlignMode）
    P_FLASH_QUALITY     = 299,   // 播放质量（Quality）
    P_FLASH_CURRENT_FRAME = 300, // 当前帧（CurrentFrame）
    P_FLASH_PLAYING     = 301,   // 播放状态（Playing）
    P_FLASH_TAB_ORDER   = 302,   // 停用顺序
    P_FLASH_BGCOLOR     = 303,   // Flash 背景色（BackgroundColor）
    P_SOLID_TOPLINE     = 304,   // 实体区域顶线是否显示
    P_PACKET_ENABLED    = 305,   // 封包组件：启用
    P_PACKET_PORT       = 306,   // 封包组件：端口过滤（0=全部）
    P_PROXY_ENABLED     = 307,   // 本地代理：启用
    P_PROXY_LISTEN      = 308,   // 本地代理：监听端口
    P_PROXY_HOST        = 309,   // 本地代理：目标主机
    P_PROXY_TARGET_PORT = 310,   // 本地代理：目标端口
    P_WEB_WS_CAPTURE    = 311,   // WPF网页：WebSocket 抓包/改写
    P_WEB_WS_RULES      = 312    // WPF网页：WebSocket 规则（一行一条）
};

enum ELWP_EFFECT
{
    EF_NONE   = 0,
    EF_SHADOW = 1,
    EF_GLOW   = 2,
    EF_BLUR   = 3
};

// 事件索引（每个类型都从 0 开始）
enum ELWP_EVENT
{
    E_SIZE       = 0,
    E_CLICK      = 0,
    E_MENU_CLICK = 0
};

// 属性数据块：固定尺寸、按字节保存，允许旧 v1 块按长度覆盖。
#pragma pack(push, 1)
struct UnitBlob
{
    DWORD    magic;
    INT      version;
    INT      kind;

    COLORREF bg;
    COLORREF fg;
    COLORREF border;
    INT      radius;
    INT      enabled;
    INT      borderless;
    INT      padding;
    INT      fontSize;

    char     tag[64];
    char     title[128];
    char     text[256];

    // ---- v2：菜单、特效、动画、宿主 ----
    char     menuItems[512];
    INT      effect;
    COLORREF effectColor;
    INT      effectAlpha;
    INT      effectBlur;
    INT      effectDepth;
    INT      effectDir;
    INT      effectOpacity;
    INT      animate;
    INT      hideHost;
    INT      menuFontSize;
    COLORREF menuBg;
    COLORREF menuFg;
    INT      menuRadius;

    // ---- v3：底图 / 窗口控制 ----
    char     imageFile[260];
    INT      imageMode;
    INT      movable;
    INT      btnMin;
    INT      btnMax;
    INT      btnClose;
    INT      dpiScale;

    // ---- v4：菜单栏布局 / 底图 / 半透明磨砂 ----
    INT      menuOrient;
    char     menuImage[260];
    INT      menuImageMode;
    INT      menuOpacity;
    INT      menuBlur;

    // ---- v5：字体 / 文本对齐 ----
    char     fontName[64];
    INT      fontBold;
    INT      fontItalic;
    INT      fontUnderline;
    INT      textAlign;    // 0 左 / 1 中 / 2 右（按钮）
    INT      textValign;   // 0 上 / 1 中 / 2 下（按钮）

    // ---- v6：布局组件 ----
    char     gridCols[128];   // 列定义
    char     gridRows[128];   // 行定义（空 = 自动）
    INT      gridGapX;
    INT      gridGapY;
    INT      stackOrient;     // 0 垂直 / 1 水平
    INT      stackSpacing;
    INT      stackStretch;
    INT      wrapOrient;      // 0 垂直 / 1 水平
    INT      wrapGapX;
    INT      wrapGapY;
    // 以下为所有子组件的“布局附加属性”
    INT      dockEdge;        // 0 填充 / 1 左 / 2 上 / 3 右 / 4 下
    INT      gridRow;         // -1 自动
    INT      gridCol;         // -1 自动
    INT      gridRowSpan;
    INT      gridColSpan;

    // ---- v7：标签页 / 展开面板 ----
    INT      tabIndex;
    INT      expanded;
    char     tabItems[256];
    INT      pageIndex;
    INT      tabHeaderPos;
    INT      tabTextVert;
    INT      tabHideHeader;
    COLORREF tabHeaderBg;
    COLORREF tabHeaderSel;
    COLORREF tabHeaderFg;
    char     tabImageFile[260];
    COLORREF tabPageBg;
    INT      tabDefaultColors;
    INT      tabHeaderW;
    INT      tabHeaderH;
    INT      tabHeaderNav;
    INT      labelTransparent;
    INT      labelBorderless;
    INT      labelBorderWidth;
    INT      labelFrost;
    INT      labelFrostBlur;

    // ---- v12：编辑框 ----
    char     editHint[128];
    INT      editMultiline;
    INT      editReadOnly;
    INT      editMaxLength;

    // ---- v13：密码框 ----
    char     passwordChar[32];

    // ---- v14：复选框 ----
    INT      checkedState;

    // ---- v15：单选按钮 ----
    char     radioGroup[32];

    // ---- v16：切换按钮 ----
    COLORREF checkedBg;
    COLORREF checkedFg;

    // ---- v18：组合框 ----
    char     comboItems[512];
    INT      selectedIndex;
    INT      comboEditable;

    // ---- v19：数值框 ----
    DOUBLE   numberValue;
    DOUBLE   numberMin;
    DOUBLE   numberMax;
    DOUBLE   numberStep;
    INT      numberDecimals;

    // ---- v20：滑块 ----
    DOUBLE   sliderMin;
    DOUBLE   sliderMax;
    DOUBLE   sliderValue;
    DOUBLE   sliderStep;
    INT      sliderOrient;
    INT      sliderShowValue;

    // ---- v21：进度条 ----
    DOUBLE   progressMin;
    DOUBLE   progressMax;
    DOUBLE   progressValue;
    INT      progressOrient;
    INT      progressShowText;
    INT      progressIndeterminate;
    INT      progressSystemStyle;
    char     progressBgImage[260];
    char     progressFillImage[260];
    char     progressThumbImage[260];
    INT      progressImageMode;

    // ---- v22：图片框 ----
    char     imageSource[520];
    char     imageAnim[64];

    // ---- v24：超链接 ----
    char     linkUrl[520];
    COLORREF linkVisited;
    COLORREF linkHover;

    // ---- v25：提示 ----
    INT      tipAutoHide;
    INT      tipVisible;

    // ---- v26：分隔线 ----
    INT      sepOrient;
    INT      sepThickness;
    COLORREF sepColor;

    // ---- v27：日期选择 ----
    char     dateText[32];
    char     dateFormat[64];
    char     dateMin[32];
    char     dateMax[32];
    INT      dateShowWeek;
    INT      dateEditable;

    // ---- v28：日历 ----
    char     calDate[32];
    char     calMin[32];
    char     calMax[32];
    INT      calShowWeek;
    INT      calShowToday;
    INT      calMode;       // 0 单日 / 1 日期范围 / 2 多选

    // ---- v29：颜色选择器 ----
    COLORREF colorValue;
    INT      colorAlpha;      // 0-255
    INT      colorShowAlpha;  // 调色板显示透明度滑杆
    char     colorPresets[512];
    INT      colorPanelMode;  // 1 = 整块面板直接显示在组件里

    // ---- v31：窗口实体区域 ----
    INT      solidRegion;     // 1 = 内容区为实心背景，只磨标题栏/边框

    // ---- v32：实体区域圆角 ----
    INT      solidRadius;     // -1 = 跟随窗口圆角；0-64 = 指定圆角

    // ---- v34：窗口标题栏图标 ----
    char     iconFile[260];   // PNG/ICO/BMP 路径

    // ---- v35：等待动画 ----
    INT      spinStyle;       // 0 环形 / 1 圆点 / 2 脉冲
    INT      spinWidth;       // 线宽
    INT      spinRadius;      // 半径（0=自动）
    INT      spinSpeed;       // 度/秒
    INT      spinAuto;        // 自动播放
    INT      spinPlaying;     // 当前是否播放

    // ---- v36：列表框 ----
    char     listItems[4096]; // 一行一个项目
    INT      listSelected;    // 选中项（-1 无）
    INT      listMulti;       // 多选
    INT      listScroll;      // 显示滚动条

    // ---- v37：列表视图 ----
    char     viewColumns[1024]; // 列定义：名称:120,说明:260
    INT      viewMode;          // 0 列表 / 1 详情

    // ---- v38：数据表格 ----
    COLORREF tableAltBg;        // 行交替背景色

    // ---- v39：数据表格编辑/行号 ----
    INT      tableEditable;
    INT      tableRowNo;

    // ---- v40：分页条 ----
    INT      pagerMode;
    INT      pagerPage;
    INT      pagerSize;
    INT      pagerTotal;
    INT      pagerPages;

    // ---- v41：数据绑定（C07） ----
    DWORD    bindFormId;        // 数据集合所属窗体
    DWORD    bindUnitId;        // 数据集合组件 ID
    INT      bindAutoColumns;   // 自动套用列定义
    INT      bindAutoRefresh;   // 数据集合变化时自动刷新
    DWORD    bindPagerFormId;   // 绑定分页条所属窗体
    DWORD    bindPagerUnitId;   // 绑定分页条组件 ID

    // ---- v42：右键菜单（D03，复用 WPF菜单） ----
    INT      menuMode;          // 0 菜单栏 / 1 右键菜单
    DWORD    ctxTargetFormId;   // 目标组件所属窗体
    DWORD    ctxTargetUnitId;   // 目标组件 ID

    // ---- v43：状态栏（D05） ----
    char     statusRight[256];  // 右侧文本

    // ---- v44：通知条（D10） ----
    INT      notifyType;        // 0 信息 / 1 成功 / 2 警告 / 3 错误
    char     notifyIcon[260];   // 图标路径（可选）
    INT      notifyClosable;    // 显示关闭按钮
    INT      notifyAutoClose;   // 自动关闭毫秒（0=不自动）

    // ---- v45：托盘图标（D09） ----
    char     trayIcon[260];     // ICO/BMP 文件
    char     trayTip[128];      // 提示文字
    char     trayMenu[512];     // 右键菜单项
    INT      trayVisible;       // 是否显示托盘图标

    // ---- v46：工具栏（D04） ----
    INT      toolIconSize;      // 图标像素
    INT      toolShowText;      // 是否显示文字
    INT      toolOrient;        // 0 水平 / 1 垂直
    INT      toolSpacing;       // 项目间距

    // ---- v47：形状（E02） ----
    INT      shapeType;         // 0 矩形 / 1 椭圆 / 2 线 / 3 路径
    COLORREF shapeFill;
    COLORREF shapeStroke;
    INT      shapeStrokeWidth;
    char     shapePath[512];
    INT      shapeOpacity;      // 0-100
    INT      shapeLineDir;      // 0 水平 / 1 垂直 / 2 斜线

    // ---- v48：媒体播放器（E01） ----
    char     mediaFile[520];
    INT      mediaAutoplay;
    INT      mediaLoop;
    INT      mediaMute;
    INT      mediaVolume;       // 0-100
    INT      mediaControls;
    INT      mediaFrameMode;
    INT      mediaStretch;      // 0 适应 / 1 填充 / 2 原始 / 3 拉伸
    INT      mediaTime;         // 当前毫秒（缓存）
    INT      mediaFrame;        // 当前帧（缓存）
    INT      mediaDuration;     // 总毫秒（缓存）
    INT      mediaFrames;       // 总帧数（缓存）
    INT      mediaTransparent;  // 透明背景

    // ---- v49：网页浏览（E04） ----
    char     webUrl[2048];
    INT      webDevTools;
    char     webUserData[520];
    INT      webCapture;
    char     webFilter[1024];
    char     webRedirect[2048];
    INT      webIntercept;
    char     webInject[4096];

    // ---- v50：窗口透明开关 ----
    INT      winTransparent;

    // ---- v51：网页显示区圆角 ----
    INT      webRadius;         // 像素；0 = 直角

    // ---- v52：绘图板（E03） ----
    INT      drawPen;           // 画笔颜色 COLORREF
    INT      drawWidth;         // 画笔粗细
    INT      drawMode;          // 0 画笔 / 1 橡皮 / 2 选择
    INT      drawReadonly;      // 只读

    // ---- v53：图表（E05） ----
    INT      chartType;         // 0 折线 / 1 柱状 / 2 饼图
    char     chartData[4096];   // 标签,数值（一行一个）
    char     chartTitle[256];   // 标题
    INT      chartLegend;       // 显示图例
    INT      chartValues;       // 显示数值
    INT      chartGrid;         // 显示网格
    COLORREF chartColor1;
    COLORREF chartColor2;
    COLORREF chartColor3;

    // ---- v54：动画控制器（E06） ----
    INT      animTarget;        // 目标组件句柄（运行期）
    INT      animProp;          // 0-7
    DOUBLE   animFrom;
    DOUBLE   animTo;
    INT      animDuration;      // ms
    INT      animDelay;         // ms
    INT      animEasing;        // 0-4
    INT      animLoop;
    INT      animAutoReverse;
    INT      animAutoStart;

    // ---- v55：变换控制器（E07） ----
    INT      transTarget;
    DOUBLE   transRotate;
    DOUBLE   transScaleX;
    DOUBLE   transScaleY;
    DOUBLE   transTranslateX;
    DOUBLE   transTranslateY;
    DOUBLE   transSkewX;
    DOUBLE   transSkewY;
    DOUBLE   transOriginX;
    DOUBLE   transOriginY;
    INT      transAutoApply;

    // ---- v56：Flash 浏览器（E08） ----
    char     flashUrl[1024];
    INT      flashEngine;       // 0 自动 / 1 Ruffle / 2 IE
    INT      flashAutoplay;
    INT      flashLoop;
    INT      flashScale;        // 0-3
    INT      flashControls;
    INT      flashMute;
    INT      flashFullscreen;
    char     flashRuffleDir[260];
    char     flashVars[512];
    char     flashRedirect[2048];
    INT      flashMenu;

    // ---- v58：Adobe Flash ActiveX 属性 ----
    char     flashMovieData[1024];
    INT      flashScriptAccess;
    char     flashSwRemote[512];
    INT      flashEmbedMovie;
    INT      flashDeviceFont;
    char     flashBase[512];
    char     flashSAlign[32];
    INT      flashWMode;
    INT      flashAlignMode;
    INT      flashQuality;
    INT      flashCurrentFrame;
    INT      flashPlaying;
    INT      flashTabOrder;
    COLORREF flashBgColor;

    // ---- v59 ----
    INT      solidTopLine;   // 实体区域磨砂时是否显示顶部 1px 线

    // ---- v60 ----
    INT      packetEnabled;  // Recv/Send 封包组件启用
    INT      packetPort;     // 0=全部端口

    // ---- v61：本地 TCP 代理 ----
    INT      proxyEnabled;
    INT      proxyListen;
    char     proxyHost[256];
    INT      proxyTargetPort;

    // ---- v62：WebView2 WebSocket CDP/JS ----
    INT      webWsCapture;
    char     webWsRules[2048];
};
#pragma pack(pop)

// 原生组件对象。所有字段只允许在 UI 线程读写；跨线程只通过注册表拿 HWND。
struct CUnit
{
    HWND      hwnd;
    HUNIT     eunit;        // 易系统 CWnd*，即 ITF_CREATE_UNIT 返回的 HUNIT
    DWORD     formId;
    DWORD     unitId;
    INT       kind;
    BOOL      design;
    UnitBlob  prop;

    INT       bridgeId;     // 0 表示未接入托管
    INT       ownerBridge;  // 所属 WPF窗口 的 bridgeId
    BOOL      bridgeReady;  // 托管侧已确认创建成功
    BOOL      bridgeFailed; // 托管侧明确失败
    BOOL      hostHidden;   // 是否已隐藏宿主窗体标题栏
    LONG      hostStyle;    // 隐藏前的宿主窗口样式
    BOOL      hostStyleSaved;
    BOOL      suppressShow;
    BOOL      trayAdded;    // 托盘图标已加入
    HICON     trayIcon;     // 当前托盘图标（删除时 DestroyIcon）
    BOOL      visible;
    BOOL      hover;
    INT       hoverIndex;
    BOOL      pressed;
    BOOL      trackingMouse;
    UINT_PTR  timer;
    RECT      lastRect;
    COLORREF  parentBg;
    BOOL      bgSampled;
    CUnit*    bindParent;   // 创建时归属的容器（分组框/标签页/展开面板/弹出层）
    POINT     bindOffset;   // 相对父容器的偏移（屏幕坐标差）
    BOOL      movingChildren;
    HWND      editHwnd;     // 编辑框：原生回退用的标准 EDIT 子窗口
    HWND      editHintWnd;  // 编辑框：原生回退用的提示文字 STATIC
    HWND      checkHwnd;    // 复选框/单选/切换：原生回退用的 BUTTON
    HWND      comboHwnd;    // 组合框：原生回退用的 COMBOBOX
    HWND      trackHwnd;    // 滑块：原生回退用的 TRACKBAR
    HWND      progressHwnd; // 进度条：原生回退用的 PROGRESS
    HWND      listHwnd;     // 列表框：原生回退用的 LISTBOX
    INT       viewVirtualRows;   // 导入虚表后的数据行数
    INT       viewVirtualHeader; // 虚表首行是否表头
    INT       viewVirtualStructure;
    char      viewDataFile[260];
    char*     dataText;      // WPF数据工具：JSON/XML 原文
    INT       dataKind;      // 1=JSON 2=XML
    HWND      imageHwnd;    // 图片框：原生回退用的 STATIC
    HWND      linkHwnd;     // 超链接：原生回退用的 STATIC
    HWND      tipHwnd;      // 提示：原生回退用的 STATIC
    HWND      dateHwnd;     // 日期选择：原生回退用的 STATIC
    void*     dsRows;       // 数据集合：动态行存储（std::vector<std::string>*）
    INT       calYear;      // 日历：原生回退当前显示的年/月
    INT       calMonth;
    INT       spinAngle;    // 等待动画：原生回退当前角度
    HFONT     editFont;
    HBRUSH    editBrush;
    BOOL      suppressEditEvent;
    DWORD     bornTick;
    void*     proxyState;   // 本地代理运行状态
};

// ---------------------------------------------------------------------------
// 基础服务

extern HINSTANCE       g_hInst;
extern PFN_NOTIFY_SYS  g_notifySys;

INT   WINAPI NotifySys(INT nMsg, DWORD dwParam1 = 0, DWORD dwParam2 = 0);
void  PacketEnsureHook();
void  ProxyApply(CUnit* u);
void  ProxyStop(CUnit* u);
BOOL  PacketProxyCapture(CUnit* u, INT eventIndex, const BYTE* data, INT size,
                         BYTE** repl, INT* replSize, BOOL* drop);
void* SysAlloc(size_t n);
void  SysFree(void* p);
char* CloneGbkText(const char* text);
void  CopyGbk(char* dst, size_t cap, const char* src);
void  CopyApiText(char* dst, size_t cap, const char* src);
void  Trace(const char* fmt, ...);
HMODULE SelfModule();

// ---------------------------------------------------------------------------
// 组件注册表

void   RegisterUnit(CUnit* u);
void   UnregisterUnit(CUnit* u);
CUnit* UnitByHandle(HUNIT h);
CUnit* UnitByIds(DWORD formId, DWORD unitId);
CUnit* UnitByHwnd(HWND hwnd);
HWND   HwndByBridge(INT bridgeId);
INT    SnapshotUnits(CUnit** out, INT max);

// ---------------------------------------------------------------------------
// 数据绑定（binding.cpp）
//
// 列表视图/数据表格可绑定到 WPF数据集合；可选再绑定一个 WPF分页条，
// 绑定后由数据集合的当前页决定显示哪些行。绑定是单向的：数据集合 -> 视图。

BOOL   IsBindViewKind(INT kind);
CUnit* BindingResolveDataSet(CUnit* target);
CUnit* BindingResolvePager(CUnit* target);
BOOL   BindingActive(CUnit* target);
INT    BindingSourceHwnd(CUnit* target);
INT    BindingPagerHwnd(CUnit* target);
BOOL   BindingBindHandle(CUnit* target, HWND hDataset);
BOOL   BindingBindId(CUnit* target, INT unitId);
BOOL   BindingBindPagerHandle(CUnit* target, HWND hPager);
BOOL   BindingBindPagerId(CUnit* target, INT unitId);
void   BindingUnbind(CUnit* target);
void   BindingSync(CUnit* target);
INT    BindingRefresh(CUnit* target);
void   RefreshBoundViews(CUnit* dataset);
void   RefreshViewsForPager(CUnit* pager);
void   RefreshNativeListChild(CUnit* u);

// ---------------------------------------------------------------------------
// 事件

void FireEvent(CUnit* u, INT eventIndex, INT argCount, const INT* args, const char* gbkText);
void FireEventBin(CUnit* u, INT eventIndex, INT argCount, const INT* args, const BYTE* data, INT size);

// ---------------------------------------------------------------------------
// 托管桥

#define ELWP_MSG_COMMAND   (WM_APP + 100)   // 原生 -> 托管：BridgeCommand*
#define ELWP_MSG_GET_RTF   (WM_APP + 101)   // 原生 -> 托管：同步取 RTF，lParam=临时文件路径
#define ELWP_MSG_DIALOG    (WM_APP + 102)   // 原生 -> 托管：同步对话框（DialogRequest*）
#define ELWP_MSG_WORK      (WM_APP + 103)   // 原生 -> 托管：同步二进制/文本工作（BinWorkRequest*）
#define ELWP_MSG_EVENT     (WM_APP + 10)    // 托管 -> 原生（内部转投）：EventPacket*
#define ELWP_MSG_PACKET_EVENT (WM_APP + 21)  // 封包线程 -> 组件 UI 线程：PacketEventPacket*

struct PacketEventPacket
{
    CUnit* unit;
    INT    eventIndex;
    INT    argCount;
    INT    args[2];
    const BYTE* data;
    INT    size;
    HANDLE done;
};

enum ELWP_BRIDGE_CMD
{
    BC_CREATE  = 1,
    BC_SET     = 2,
    BC_GEOM    = 3,
    BC_VIS     = 4,
    BC_DESTROY = 5,
    BC_ATTACH  = 6,
    BC_ACTIVATE = 7
};

// 托管 -> 原生回调（在 WPF 线程上执行；只允许做 PostMessage 级别的操作）
typedef void (__stdcall *PFN_ELWP_EVENT)(INT bridgeId, INT eventId, INT arg, LPCSTR utf8Text);

enum ELWP_EVENT_ID
{
    EV_CLICK  = 0,
    EV_MENU   = 1,
    EV_READY  = 3,
    EV_FAILED = 4,
    EV_CLOSE  = 5,
    EV_TEXT   = 6,   // 文本被改变（arg=0，文本在 utf8Text）
    EV_ENTER  = 7,   // 按下回车
    EV_CHECK  = 8,   // 复选框选中变化（arg=0/1）
    EV_SELCHANGE = 9, // 组合框选中项变化（arg=索引）
    EV_NUMBER = 10,   // 数值框/滑块/进度条数值变化（arg=0，数值在 dblArg）
    EV_LOAD   = 11,   // 图片加载完成（arg=1 成功 / 0 失败）
    EV_MEDIA_POS  = 12, // 播放位置（arg=毫秒，文本=帧号）
    EV_MEDIA_OPEN = 13, // 打开完成（arg=总毫秒，文本=总帧数）
    EV_MEDIA_END  = 14, // 播放完成
    EV_MEDIA_ERR  = 15, // 播放错误（文本=错误信息）
    EV_WEB_NAV    = 16, // 导航完成（文本=URL）
    EV_WEB_REQ    = 17, // 网络请求（文本=JSON）
    EV_WEB_RESP   = 18, // 网络响应（文本=JSON）
    EV_WEB_CONSOLE= 19, // 控制台（文本）
    EV_WEB_ERROR  = 20, // 错误（文本）
    EV_WEB_WS_SEND = 26, // WebSocket 发送（JSON）
    EV_WEB_WS_RECV = 27, // WebSocket 接收（JSON）
    EV_DRAW_CHANGED = 21, // 绘图板内容变化（arg=笔画数）
    EV_CHART_CLICK  = 22, // 图表数据点被单击（arg=索引，文本=标签）
    EV_ANIM_DONE    = 23, // 动画完成
    EV_FLASH_LOAD   = 24, // Flash/页面加载完成（文本=地址）
    EV_FLASH_ERROR  = 25  // Flash/页面加载失败（文本=错误）
};

#pragma pack(push, 1)
struct BridgeCommand
{
    UINT     size;
    UINT     type;
    INT      bridgeId;
    INT      ownerBridge;
    INT      kind;
    INT_PTR  hwnd;          // 原生组件窗口（用于取宿主/DPI）
    RECT     rect;          // create/geom：组件屏幕矩形
    UnitBlob prop;          // create：完整属性
    INT      propId;
    INT      intValue;
    char     text[4096];    // 命令文本（重定向规则/注入脚本可能较长，别再卡 512）
    INT      utf8Mode;      // 文本字段是否 UTF-8（0=GBK 兼容模式）
    DOUBLE   dblValue;
};
#pragma pack(pop)

// 托管回调投递到 UI 线程的事件包（malloc/free，跨线程只传裸指针）
struct EventPacket
{
    INT  eventId;
    INT  arg;
    char* text;
};

// 同步对话框请求：原生 UI 线程 SendMessage 到 WPF 消息窗口，托管侧
// 弹出 WPF 消息框/文件对话框并写回 result/resultText。字符串一律 UTF-8。
#pragma pack(push, 1)
struct DialogRequest
{
    UINT size;
    INT  type;          // 0 信息 / 1 警告 / 2 错误 / 3 询问 / 4 打开文件 / 5 保存文件 / 6 选择文件夹
    INT  buttons;       // 0 确定 / 1 是-否 / 2 是-否-取消
    INT  result;        // 1 确定 / 2 取消 / 6 是 / 7 否
    char title[256];
    char text[4096];
    char filter[512];
    char initial[520];
    char resultText[520];
    INT  timeout;       // 毫秒；>0 时到点自动关闭并返回 2（取消）；追加在末尾以便旧 Core.dll 兼容
};
#pragma pack(pop)

BOOL BridgeShowDialog(DialogRequest* req);

// 同步“二进制/文本工作”请求：zlib 压缩/解压、正则替换。
// 输入输出都传指针（不走 4KB 桥接文本），所以 10-20MB 文本也能直接处理。
// 托管侧在后台线程处理，处理完把 outPtr 指向 LocalAlloc 的内存并 SetEvent(done)。
#pragma pack(push, 1)
struct BinWorkRequest
{
    UINT      size;
    INT       op;           // 1=zlib压缩 2=zlib解压 3=正则替换 4=HTTP GET 5=正则提取
    INT       result;       // 0=成功，非 0=失败
    INT       count;        // 正则替换次数 / HTTP 状态码
    INT       utf8;         // 1=文本按 UTF-8，0=GBK
    UINT_PTR  inPtr;        // 输入数据：字节集数据区 / 文本
    INT       inSize;
    UINT_PTR  patPtr;       // 正则模式
    INT       patSize;
    UINT_PTR  repPtr;       // 替换文本（支持 $1 分组）
    INT       repSize;
    UINT_PTR  outPtr;       // 托管分配的输出（LocalAlloc；原生用完 LocalFree）
    INT       outSize;
    UINT_PTR  done;         // 手工重置事件，托管处理完 SetEvent
    INT       timeoutMs;    // HTTP 超时（毫秒），0=默认 30000
    INT       regexFlags;   // 正则选项：1=忽略大小写 2=多行 4=单行 8=忽略空白
    UINT_PTR  methodPtr;    // HTTP 方法
    INT       methodSize;
    UINT_PTR  cookiePtr;    // Cookie 字符串
    INT       cookieSize;
    UINT_PTR  uaPtr;        // User-Agent
    INT       uaSize;
    char      error[512];   // UTF-8 错误信息
};
#pragma pack(pop)

BOOL BridgeWork(BinWorkRequest* req);

// ---------------------------------------------------------------------------
// 绘制（paint.cpp）

void PaintUnit(CUnit* u, HDC dc, const RECT& rc);
void UnitLabel(CUnit* u, char* out, size_t cap);
INT  HitMenuItem(CUnit* u, INT x, INT y);
BOOL GetMenuItem(CUnit* u, INT index, char* out, size_t cap);
BOOL HitCloseButton(CUnit* u, INT x, INT y);
INT  HitTabHeader(CUnit* u, INT x, INT y);

// 日历日期/网格工具（paint.cpp 与 unit.cpp 共用）
BOOL DateParseYmd(const char* text, INT* y, INT* m, INT* d);
INT  DateDaysInMonth(INT y, INT m);
INT  DateWeekdayMon(INT y, INT m, INT d);
// 命中测试：返回 FALSE 表示点在空白/表头但无日期；navDir = -1 上一月 / +1 下一月 / 0 无。
BOOL CalendarHitTest(CUnit* u, INT x, INT y, char* outDate, size_t cap, INT* navDir);

// 颜色选择器「面板模式」布局：色块格子 + 两个图标按钮 + 预览区。
// 返回色块数量；按钮/预览矩形为组件客户区坐标。
INT  ColorPanelLayout(CUnit* u, const RECT& rc, RECT cells[16],
                      RECT* pickBtn, RECT* sysBtn, RECT* preview);
// 取「预设色板」里的颜色（空则用内置 16 色）。
INT  ColorPickerPalette(CUnit* u, COLORREF* out, INT max);

// WPF数据集合：动态行存储（超出属性块 4096 字节的运行期数据放在这里）
void DataSetDispose(CUnit* u);
void NotifySetVisible(CUnit* u, BOOL show);
void TrayApply(CUnit* u);
void TrayRemove(CUnit* u);
void TrayOnCallback(CUnit* u, LPARAM lParam);
void TrayShowMenu(CUnit* u);
INT  ToolbarHitTest(CUnit* u, INT x, INT y);
BOOL ToolbarItemText(CUnit* u, INT index, char* out, size_t cap);
INT  DataSetRowCount(CUnit* u);
BOOL DataSetRowLine(CUnit* u, INT index, char* out, size_t cap);

BOOL BridgeActive();
HWND BridgeMessageWindow();
extern BOOL g_utf8Mode;
BOOL BridgeStart();
void BridgeCreate(CUnit* u, INT ownerBridge);
void BridgeAttach(CUnit* u, INT ownerBridge);
void BridgeSet(CUnit* u, INT propId, INT intValue, const char* gbkText);
void BridgeSetDouble(CUnit* u, INT propId, DOUBLE value);
void BridgeSetSync(CUnit* u, INT propId, INT intValue, const char* gbkText);
void BridgeGeometry(CUnit* u);
void BridgeVisibility(CUnit* u, BOOL show);
void BridgeDestroy(CUnit* u);
void BridgeActivate(CUnit* u);

// ---------------------------------------------------------------------------
// 组件类型的接口入口（libinfo.cpp 使用）

PFN_INTERFACE WINAPI Interface_Window(INT no);
PFN_INTERFACE WINAPI Interface_Panel(INT no);
PFN_INTERFACE WINAPI Interface_Button(INT no);
PFN_INTERFACE WINAPI Interface_Menu(INT no);
PFN_INTERFACE WINAPI Interface_Grid(INT no);
PFN_INTERFACE WINAPI Interface_Stack(INT no);
PFN_INTERFACE WINAPI Interface_Dock(INT no);
PFN_INTERFACE WINAPI Interface_Wrap(INT no);
PFN_INTERFACE WINAPI Interface_Canvas(INT no);
PFN_INTERFACE WINAPI Interface_Border(INT no);
PFN_INTERFACE WINAPI Interface_Scroll(INT no);
PFN_INTERFACE WINAPI Interface_Group(INT no);
PFN_INTERFACE WINAPI Interface_Tabs(INT no);
PFN_INTERFACE WINAPI Interface_Expand(INT no);
PFN_INTERFACE WINAPI Interface_Split(INT no);
PFN_INTERFACE WINAPI Interface_Popup(INT no);
PFN_INTERFACE WINAPI Interface_Label(INT no);
PFN_INTERFACE WINAPI Interface_Edit(INT no);
PFN_INTERFACE WINAPI Interface_Password(INT no);
PFN_INTERFACE WINAPI Interface_RichText(INT no);
PFN_INTERFACE WINAPI Interface_Check(INT no);
PFN_INTERFACE WINAPI Interface_Radio(INT no);
PFN_INTERFACE WINAPI Interface_Toggle(INT no);
PFN_INTERFACE WINAPI Interface_Combo(INT no);
PFN_INTERFACE WINAPI Interface_Number(INT no);
PFN_INTERFACE WINAPI Interface_Slider(INT no);
PFN_INTERFACE WINAPI Interface_Progress(INT no);
PFN_INTERFACE WINAPI Interface_Image(INT no);
PFN_INTERFACE WINAPI Interface_Link(INT no);
PFN_INTERFACE WINAPI Interface_Tip(INT no);
PFN_INTERFACE WINAPI Interface_Separator(INT no);
PFN_INTERFACE WINAPI Interface_Date(INT no);
PFN_INTERFACE WINAPI Interface_Calendar(INT no);
PFN_INTERFACE WINAPI Interface_ColorPicker(INT no);
PFN_INTERFACE WINAPI Interface_Loading(INT no);
PFN_INTERFACE WINAPI Interface_ListBox(INT no);
PFN_INTERFACE WINAPI Interface_ListView(INT no);
PFN_INTERFACE WINAPI Interface_Table(INT no);
PFN_INTERFACE WINAPI Interface_Tree(INT no);
PFN_INTERFACE WINAPI Interface_DataTool(INT no);
PFN_INTERFACE WINAPI Interface_Pager(INT no);
PFN_INTERFACE WINAPI Interface_DataSet(INT no);
PFN_INTERFACE WINAPI Interface_Status(INT no);
PFN_INTERFACE WINAPI Interface_Notify(INT no);
PFN_INTERFACE WINAPI Interface_Tray(INT no);
PFN_INTERFACE WINAPI Interface_Toolbar(INT no);
PFN_INTERFACE WINAPI Interface_Shape(INT no);
PFN_INTERFACE WINAPI Interface_Draw(INT no);
PFN_INTERFACE WINAPI Interface_Chart(INT no);
PFN_INTERFACE WINAPI Interface_Anim(INT no);
PFN_INTERFACE WINAPI Interface_Trans(INT no);
PFN_INTERFACE WINAPI Interface_Flash(INT no);
PFN_INTERFACE WINAPI Interface_FlashPlayer(INT no);
PFN_INTERFACE WINAPI Interface_Recv(INT no);
PFN_INTERFACE WINAPI Interface_Send(INT no);
PFN_INTERFACE WINAPI Interface_Proxy(INT no);
PFN_INTERFACE WINAPI Interface_Media(INT no);
PFN_INTERFACE WINAPI Interface_Web(INT no);

