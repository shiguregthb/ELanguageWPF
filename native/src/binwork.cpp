// ELanguageWPF - zlib 压缩/解压 + 正则替换（全局命令）
//
// 输入输出都直接走指针（E 程序里本来就是大块内存），不经过 4KB 桥接文本，
// 所以 10-20MB 文本也能处理。真正的计算在托管侧（.NET）。
#include "elwp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char g_lastError[1024] = { 0 };
static INT  g_lastCount = 0;

// 本地源码里的中文常量受 /execution-charset:.936 影响，运行时是 GBK；
// 托管侧回传的错误串则是 UTF-8。两个入口分开转换，避免错误串为空或乱码。
static void SetLastErrorGbk(const char* gbk)
{
    g_lastError[0] = 0;
    if (gbk == NULL || gbk[0] == 0)
        return;

    if (!g_utf8Mode)
    {
        strncpy_s(g_lastError, sizeof(g_lastError), gbk, _TRUNCATE);
        return;
    }

    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(936, 0, gbk, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, g_lastError, sizeof(g_lastError), NULL, NULL);
}

static void SetLastErrorUtf8(const char* utf8)
{
    g_lastError[0] = 0;
    if (utf8 == NULL || utf8[0] == 0)
        return;

    if (g_utf8Mode)
    {
        strncpy_s(g_lastError, sizeof(g_lastError), utf8, _TRUNCATE);
        return;
    }

    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(936, 0, w, -1, g_lastError, sizeof(g_lastError), NULL, NULL);
}

// 字节集布局探测：易语言的字节集头有两种可能（不同版本/编译器差异）：
//   A：m_pBin -> [refcount][size][data]        （SDK CloneBinData 的做法）
//   B：m_pBin -> data，头在 data-8：[refcount][size][data]
// 这里两种都读一下，用 refcount==1 + 长度合理 来判断，避免解压全部失效。
static BOOL ProbeBin(PMDATA_INF a, INT n, INT i, const BYTE** data, INT* sizeOut, INT* refAOut, INT* lenAOut, INT* refBOut, INT* lenBOut)
{
    if (data) *data = NULL;
    if (sizeOut) *sizeOut = 0;
    if (refAOut) *refAOut = 0;
    if (lenAOut) *lenAOut = 0;
    if (refBOut) *refBOut = 0;
    if (lenBOut) *lenBOut = 0;
    if (a == NULL || n <= i || a[i].m_pBin == NULL)
        return FALSE;

    const BYTE* p = a[i].m_pBin;
    INT refA = 0, lenA = 0, refB = 0, lenB = 0;
    __try
    {
        refA = *(const INT*)p;
        lenA = *(const INT*)(p + sizeof(INT));
        refB = *(const INT*)(p - sizeof(INT) * 2);
        lenB = *(const INT*)(p - sizeof(INT));
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        refB = -1;
        lenB = -1;
    }

    // 不要死认 refcount==1：E 里同一个字节集被多次引用时 refcount 可能 >1。
    // 用“ref 是小正整数 + 长度合理”判断，既兼容 A 布局，也能在 A 明显不对时退回 B。
    const INT kMax = 512 * 1024 * 1024;
    BOOL okA = (refA > 0 && refA < 100000 && lenA > 0 && lenA <= kMax);
    BOOL okB = (refB > 0 && refB < 100000 && lenB > 0 && lenB <= kMax);

    if (refAOut) *refAOut = refA;
    if (lenAOut) *lenAOut = lenA;
    if (refBOut) *refBOut = refB;
    if (lenBOut) *lenBOut = lenB;

    if (okB && !okA)
    {
        if (data) *data = p;
        if (sizeOut) *sizeOut = lenB;
        return TRUE;
    }
    if (okA)
    {
        if (data) *data = p + sizeof(INT) * 2;
        if (sizeOut) *sizeOut = lenA;
        return TRUE;
    }
    if (lenA > 0 && lenA <= kMax)   // 兜底：按 A 解释
    {
        if (data) *data = p + sizeof(INT) * 2;
        if (sizeOut) *sizeOut = lenA;
        return TRUE;
    }
    return FALSE;
}

static const BYTE* BinData(PMDATA_INF a, INT n, INT i, INT* sizeOut)
{
    const BYTE* data = NULL;
    INT size = 0;
    if (!ProbeBin(a, n, i, &data, &size, NULL, NULL, NULL, NULL))
        return NULL;
    if (sizeOut) *sizeOut = size;
    return data;
}

static void SetBinResult(PMDATA_INF pRet, const void* data, INT size)
{
    pRet->m_dtDataType = SDT_BIN;
    pRet->m_pBin = NULL;
    if (data == NULL || size <= 0)
        return;

    BYTE* p = (BYTE*)SysAlloc(sizeof(INT) * 2 + (size_t)size);
    if (p == NULL)
        return;
    *(INT*)p = 1;
    *(INT*)(p + sizeof(INT)) = size;
    memcpy(p + sizeof(INT) * 2, data, (size_t)size);
    pRet->m_pBin = p;
}

static void SetTextResult(PMDATA_INF pRet, const char* data, INT size)
{
    pRet->m_dtDataType = SDT_TEXT;
    pRet->m_pText = NULL;
    if (size < 0)
        size = 0;

    char* p = (char*)SysAlloc((size_t)size + 1);
    if (p == NULL)
        return;
    if (data != NULL && size > 0)
        memcpy(p, data, (size_t)size);
    p[size] = 0;
    pRet->m_pText = p;
}

// 发一次同步工作请求，并把结果/错误转成 E 的返回值。
static void RunWork(PMDATA_INF pRet, BinWorkRequest* req, BOOL asBin)
{
    req->utf8 = g_utf8Mode ? 1 : 0;

    if (!BridgeWork(req))
    {
        SetLastErrorGbk("WPF 桥未就绪（设计期或初始化失败）");
        if (asBin) SetBinResult(pRet, NULL, 0);
        else SetTextResult(pRet, "", 0);
        return;
    }

    g_lastCount = req->count;
    if (req->result != 0)
    {
        if (req->error[0])
            SetLastErrorUtf8(req->error);
        else
            SetLastErrorGbk("处理失败");
        if (asBin) SetBinResult(pRet, NULL, 0);
        else SetTextResult(pRet, "", 0);
    }
    else
    {
        g_lastError[0] = 0;
        if (asBin)
            SetBinResult(pRet, (const void*)req->outPtr, req->outSize);
        else
            SetTextResult(pRet, (const char*)req->outPtr, req->outSize);
    }

    if (req->outPtr != 0)
        LocalFree((HLOCAL)req->outPtr);
    req->outPtr = 0;
}

// ---------------------------------------------------------------------------
// zlib：直接调用系统的 32 位 zlib1.dll（compress2 / inflate），不再经过托管桥。
// 这样即使 WPF 没就绪、或者 E 在设计期调用，压缩/解压也能用；10MB 级数据
// 只是一次 native 调用，速度也更快。
//
// 解压支持：
//   - 标准 zlib 流（0x78 9C 等，windowBits=15）
//   - gzip（1F 8B，windowBits=31）
//   - 裸 deflate（windowBits=-15，仅偏移 0）
//   - 前面带自定义头的资源：在前 64 字节内找合法 zlib/gzip 头再解
//
// zlib1.dll 搜索顺序：.fne 同目录 → .fne\OgreDll → D:\Language-E\lib\OgreDll
//                     → D:\Language-E\lib → 系统目录 → PATH。
// 分发时把 32 位 zlib1.dll 放到 .fne 同目录即可，不依赖机器上已安装的版本。

#define ZLIB_OK          0
#define ZLIB_STREAM_END  1
#define ZLIB_NEED_DICT   2
#define ZLIB_ERRNO      (-1)
#define ZLIB_STREAM_ERR (-2)
#define ZLIB_DATA_ERR   (-3)
#define ZLIB_MEM_ERR    (-4)
#define ZLIB_BUF_ERR    (-5)
#define ZLIB_VER_ERR    (-6)

typedef unsigned char  ZByte;
typedef unsigned int   ZUInt;
typedef unsigned long  ZULong;

// 与 zlib.h 的 z_stream 在 Win32 下逐字段一致（56 字节）。
typedef struct ZStream
{
    ZByte*  next_in;
    ZUInt   avail_in;
    ZULong  total_in;
    ZByte*  next_out;
    ZUInt   avail_out;
    ZULong  total_out;
    char*   msg;
    void*   state;
    void*   zalloc;
    void*   zfree;
    void*   opaque;
    int     data_type;
    ZULong  adler;
    ZULong  reserved;
} ZStream;

typedef int    (__cdecl *PFN_ZCOMPRESS2)(ZByte*, ZULong*, const ZByte*, ZULong, int);
typedef ZULong (__cdecl *PFN_ZCOMPRESSBOUND)(ZULong);
typedef const char* (__cdecl *PFN_ZVERSION)(void);
typedef int    (__cdecl *PFN_ZINFLATEINIT2)(ZStream*, int, const char*, int);
typedef int    (__cdecl *PFN_ZINFLATE)(ZStream*, int);
typedef int    (__cdecl *PFN_ZINFLATEEND)(ZStream*);

typedef struct ZlibApi
{
    HMODULE              mod;
    PFN_ZCOMPRESS2       compress2;
    PFN_ZCOMPRESSBOUND   compressBound;
    PFN_ZVERSION         version;
    PFN_ZINFLATEINIT2    inflateInit2;
    PFN_ZINFLATE         inflate;
    PFN_ZINFLATEEND      inflateEnd;
    char                 path[MAX_PATH];
    char                 ver[64];
} ZlibApi;

static ZlibApi g_zlib;
static BOOL    g_zlibTried = FALSE;

static BOOL LoadZlibFrom(const char* path)
{
    if (path == NULL || path[0] == 0)
        return FALSE;

    HMODULE mod = LoadLibraryA(path);
    if (mod == NULL)
        return FALSE;

    ZlibApi api;
    ZeroMemory(&api, sizeof(api));
    api.mod = mod;
    api.compress2     = (PFN_ZCOMPRESS2)GetProcAddress(mod, "compress2");
    api.compressBound = (PFN_ZCOMPRESSBOUND)GetProcAddress(mod, "compressBound");
    api.version       = (PFN_ZVERSION)GetProcAddress(mod, "zlibVersion");
    api.inflateInit2  = (PFN_ZINFLATEINIT2)GetProcAddress(mod, "inflateInit2_");
    api.inflate       = (PFN_ZINFLATE)GetProcAddress(mod, "inflate");
    api.inflateEnd    = (PFN_ZINFLATEEND)GetProcAddress(mod, "inflateEnd");

    if (api.compress2 == NULL || api.compressBound == NULL ||
        api.inflateInit2 == NULL || api.inflate == NULL || api.inflateEnd == NULL ||
        api.version == NULL)
    {
        FreeLibrary(mod);
        return FALSE;
    }

    const char* v = api.version();
    strncpy_s(api.ver, sizeof(api.ver), v ? v : "", _TRUNCATE);
    strncpy_s(api.path, sizeof(api.path), path, _TRUNCATE);
    g_zlib = api;
    return TRUE;
}

static BOOL EnsureZlib(void)
{
    if (g_zlibTried)
        return g_zlib.mod != NULL;
    g_zlibTried = TRUE;

    char self[MAX_PATH] = { 0 };
    char dir[MAX_PATH]  = { 0 };
    if (g_hInst != NULL)
        GetModuleFileNameA(g_hInst, self, MAX_PATH);
    if (self[0] != 0)
    {
        strncpy_s(dir, sizeof(dir), self, _TRUNCATE);
        char* slash = strrchr(dir, '\\');
        if (slash != NULL)
            *slash = 0;
    }

    static const char* kNames[] = { "zlib1.dll", "zlib.dll", "zlibwapi.dll" };
    char path[MAX_PATH];

    // 1) .fne 同目录 / .fne\OgreDll
    for (int i = 0; i < 3; i++)
    {
        if (dir[0] != 0)
        {
            _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\%s", dir, kNames[i]);
            if (LoadZlibFrom(path))
                return TRUE;
            _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\OgreDll\\%s", dir, kNames[i]);
            if (LoadZlibFrom(path))
                return TRUE;
        }
    }

    // 2) 易语言安装目录（当前开发机已知位置）
    static const char* kFixed[] =
    {
        "D:\\Language-E\\lib\\OgreDll\\zlib1.dll",
        "D:\\Language-E\\lib\\zlib1.dll",
        "D:\\Language-E\\lib\\OgreDll\\zlib.dll",
        "D:\\Language-E\\lib\\zlib.dll",
    };
    for (int i = 0; i < 4; i++)
    {
        if (LoadZlibFrom(kFixed[i]))
            return TRUE;
    }

    // 3) 系统目录
    char sys[MAX_PATH] = { 0 };
    if (GetSystemDirectoryA(sys, MAX_PATH) > 0)
    {
        for (int i = 0; i < 3; i++)
        {
            _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\%s", sys, kNames[i]);
            if (LoadZlibFrom(path))
                return TRUE;
        }
    }

    // 4) 交给系统搜索 PATH
    for (int i = 0; i < 3; i++)
    {
        if (LoadZlibFrom(kNames[i]))
            return TRUE;
    }

    return FALSE;
}

static void SetZlibMissingError(void)
{
    SetLastErrorGbk(
        "找不到 32 位 zlib1.dll。已尝试：.fne 同目录、.fne\\OgreDll、"
        "D:\\Language-E\\lib\\OgreDll、系统目录、PATH。"
        "请把 zlib1.dll 放到 ELanguageWPF.fne 同目录。");
}

static BOOL LooksLikeZlib(const BYTE* p, INT len)
{
    if (p == NULL || len < 2)
        return FALSE;
    BYTE cmf = p[0];
    BYTE flg = p[1];
    if ((cmf & 0x0F) != 8)          // CM = deflate
        return FALSE;
    if ((cmf >> 4) > 7)             // CINFO <= 7
        return FALSE;
    return ((((UINT)cmf << 8) + flg) % 31) == 0;
}

static BOOL LooksLikeGzip(const BYTE* p, INT len)
{
    return p != NULL && len >= 2 && p[0] == 0x1F && p[1] == 0x8B;
}

// 在 offset 处按 windowBits 解压；成功时返回 malloc 的缓冲区，调用方 free。
static BOOL ZlibInflateAt(const BYTE* src, INT srcLen, INT offset, int windowBits,
                          BYTE** out, INT* outLen, int* zret)
{
    if (out) *out = NULL;
    if (outLen) *outLen = 0;
    if (zret) *zret = ZLIB_OK;
    if (src == NULL || offset < 0 || offset >= srcLen)
        return FALSE;

    ZStream zs;
    ZeroMemory(&zs, sizeof(zs));

    int r = g_zlib.inflateInit2(&zs, windowBits, g_zlib.ver, (int)sizeof(ZStream));
    if (r != ZLIB_OK)
    {
        if (zret) *zret = r;
        return FALSE;
    }

    zs.next_in  = (ZByte*)(src + offset);
    zs.avail_in = (ZUInt)(srcLen - offset);

    // 1MB 起步、按需倍增：解压结果通常比压缩流大，但不想为每个“候选头”
    // 一上来就分配几十 MB（错误候选可能只解出几个字节就失败）。
    size_t cap = 1024 * 1024;

    BYTE* buf = (BYTE*)malloc(cap);
    if (buf == NULL)
    {
        g_zlib.inflateEnd(&zs);
        if (zret) *zret = ZLIB_MEM_ERR;
        return FALSE;
    }

    ZULong lastIn = 0;
    ZULong lastOut = 0;

    for (;;)
    {
        if ((size_t)zs.total_out >= cap)
        {
            size_t next = cap * 2;
            if (next < cap || next > (size_t)512 * 1024 * 1024)
            {
                free(buf);
                g_zlib.inflateEnd(&zs);
                if (zret) *zret = ZLIB_MEM_ERR;
                return FALSE;
            }
            BYTE* grown = (BYTE*)realloc(buf, next);
            if (grown == NULL)
            {
                free(buf);
                g_zlib.inflateEnd(&zs);
                if (zret) *zret = ZLIB_MEM_ERR;
                return FALSE;
            }
            buf = grown;
            cap = next;
        }

        zs.next_out  = buf + (size_t)zs.total_out;
        zs.avail_out = (ZUInt)(cap - (size_t)zs.total_out);

        r = g_zlib.inflate(&zs, 0);
        if (r == ZLIB_STREAM_END)
        {
            if (out) *out = buf;
            if (outLen) *outLen = (INT)zs.total_out;
            g_zlib.inflateEnd(&zs);
            return TRUE;
        }

        if (r != ZLIB_OK)
        {
            // 输出缓冲刚好填满时，zlib 可能返回 Z_BUF_ERROR；扩容后继续。
            if (r == ZLIB_BUF_ERR && zs.avail_out == 0)
                continue;
            free(buf);
            g_zlib.inflateEnd(&zs);
            if (zret) *zret = r;
            return FALSE;
        }

        if (zs.avail_out == 0)
            continue;   // 顶部扩容

        if (zs.avail_in == 0)
        {
            free(buf);
            g_zlib.inflateEnd(&zs);
            if (zret) *zret = ZLIB_BUF_ERR;   // 数据不完整
            return FALSE;
        }

        if (zs.total_in == lastIn && zs.total_out == lastOut)
        {
            free(buf);
            g_zlib.inflateEnd(&zs);
            if (zret) *zret = ZLIB_BUF_ERR;
            return FALSE;
        }
        lastIn = zs.total_in;
        lastOut = zs.total_out;
    }
}

static const char* ZlibErrName(int r)
{
    switch (r)
    {
    case ZLIB_NEED_DICT:   return "需要字典";
    case ZLIB_ERRNO:       return "文件/参数错误";
    case ZLIB_STREAM_ERR:  return "流状态错误";
    case ZLIB_DATA_ERR:    return "数据损坏或不是压缩流";
    case ZLIB_MEM_ERR:     return "内存不足或解压结果超过 512MB";
    case ZLIB_BUF_ERR:     return "数据不完整";
    case ZLIB_VER_ERR:     return "zlib 版本不匹配";
    default:               return "未知错误";
    }
}

static BOOL FlashTempBytes(const BYTE* data, INT len, char* path, size_t cap)
{
    char dir[MAX_PATH] = { 0 };
    if (data == NULL || len < 0 || path == NULL || GetTempPathA(MAX_PATH, dir) == 0)
        return FALSE;
    static LONG seq = 0;
    LONG n = InterlockedIncrement(&seq);
    _snprintf_s(path, cap, _TRUNCATE, "%selwp-res-%lu-%ld.bin",
                dir, (unsigned long)GetCurrentProcessId(), n);
    HANDLE h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return FALSE;
    DWORD wr = 0;
    BOOL ok = WriteFile(h, data, (DWORD)len, &wr, NULL) && wr == (DWORD)len;
    CloseHandle(h);
    if (!ok) DeleteFileA(path);
    return ok;
}

// 读 Flash 组件内存资源；返回 LocalAlloc 缓冲，调用方 LocalFree。
static BOOL FlashReadBytes(CUnit* u, const char* url, BYTE** out, INT* size)
{
    *out = NULL;
    *size = 0;
    if (u == NULL || u->bridgeId == 0 || url == NULL || url[0] == 0) return FALSE;

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.size = sizeof(req);
    req.op = 6;
    req.utf8 = g_utf8Mode ? 1 : 0;
    req.inPtr = (UINT_PTR)url;
    req.inSize = (INT)strlen(url);
    INT bid = u->bridgeId;
    req.patPtr = (UINT_PTR)&bid;
    req.patSize = sizeof(INT);
    if (!BridgeWork(&req) || req.result != 0 || req.outPtr == 0 || req.outSize <= 0)
    {
        if (req.outPtr) LocalFree((HLOCAL)req.outPtr);
        return FALSE;
    }
    *out = (BYTE*)req.outPtr;
    *size = req.outSize;
    return TRUE;
}

static BOOL FlashSendReplace(CUnit* u, const char* url, const BYTE* data, INT size)
{
    char path[MAX_PATH] = { 0 };
    if (!FlashTempBytes(data, size, path, sizeof(path))) return FALSE;
    char payload[4096] = { 0 };
    _snprintf_s(payload, sizeof(payload), _TRUNCATE, "%s\n@%s", url, path);
    if (u->bridgeId)
    {
        BridgeSet(u, 1506, 0, payload);
        return TRUE;
    }
    DeleteFileA(path);
    return FALSE;
}

// 返回新缓冲（LocalAlloc），调用方 LocalFree；无匹配返回 NULL。
static BYTE* ReplaceBytesDyn(const BYTE* data, INT size, const BYTE* find, INT findLen,
                             const BYTE* repl, INT replLen, BOOL all,
                             INT* outSize, INT* outCount)
{
    *outSize = 0;
    *outCount = 0;
    if (data == NULL || find == NULL || findLen <= 0 || repl == NULL || replLen < 0)
        return NULL;

    INT count = 0;
    INT pos = 0;
    while (pos + findLen <= size)
    {
        if (memcmp(data + pos, find, (size_t)findLen) == 0)
        {
            count++;
            pos += findLen;
            if (!all) break;
        }
        else pos++;
    }
    if (count == 0) return NULL;

    INT newSize = size + count * (replLen - findLen);
    if (newSize < 0 || newSize > 512 * 1024 * 1024) return NULL;
    BYTE* out = (BYTE*)LocalAlloc(LMEM_FIXED, (SIZE_T)newSize);
    if (out == NULL) return NULL;

    INT src = 0, dst = 0, done = 0;
    while (src + findLen <= size && (all || done < 1))
    {
        if (memcmp(data + src, find, (size_t)findLen) == 0)
        {
            if (replLen > 0) memcpy(out + dst, repl, (size_t)replLen);
            dst += replLen;
            src += findLen;
            done++;
        }
        else out[dst++] = data[src++];
    }
    while (src < size) out[dst++] = data[src++];
    *outSize = newSize;
    *outCount = count;
    return out;
}

static INT FindBytesFrom(const BYTE* data, INT size, const BYTE* find, INT findLen, INT start)
{
    if (data == NULL || find == NULL || findLen <= 0) return -1;
    if (start < 0) start = 0;
    for (INT i = start; i + findLen <= size; i++)
        if (memcmp(data + i, find, (size_t)findLen) == 0) return i;
    return -1;
}

static INT FindBytes(const BYTE* data, INT size, const BYTE* find, INT findLen)
{
    return FindBytesFrom(data, size, find, findLen, 0);
}

// 在指定偏移替换/插入，支持长度变化。返回新缓冲（LocalAlloc）。
static BYTE* ReplaceAtOffset(const BYTE* data, INT size, INT offset, INT removeLen,
                             const BYTE* repl, INT replLen, INT* outSize)
{
    *outSize = 0;
    if (data == NULL || offset < 0 || removeLen < 0 || offset > size ||
        offset + removeLen > size || repl == NULL || replLen < 0)
        return NULL;
    INT newSize = size - removeLen + replLen;
    if (newSize < 0 || newSize > 512 * 1024 * 1024) return NULL;
    BYTE* out = (BYTE*)LocalAlloc(LMEM_FIXED, (SIZE_T)newSize);
    if (out == NULL) return NULL;
    if (offset > 0) memcpy(out, data, (size_t)offset);
    if (replLen > 0) memcpy(out + offset, repl, (size_t)replLen);
    INT tail = offset + removeLen;
    if (tail < size) memcpy(out + offset + replLen, data + tail, (size_t)(size - tail));
    *outSize = newSize;
    return out;
}

// 读取 Flash 浏览器内存缓存/替换规则里的资源字节（BinWork op 6）。
extern "C" void __cdecl Cmd_FlashGetResource(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_BIN;
    pRet->m_pBin = NULL;
    if (a == NULL || n < 2)
        return;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    if (u == NULL || (u->kind != K_FLASH && u->kind != K_FLASH_PLAYER))
    {
        SetLastErrorGbk("不是 Flash 组件");
        return;
    }
    const char* url = a[1].m_pText ? a[1].m_pText : "";
    if (url[0] == 0)
    {
        SetLastErrorGbk("URL 为空");
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.size = sizeof(req);
    req.op = 6;
    req.inPtr = (UINT_PTR)url;
    req.inSize = (INT)strlen(url);
    INT bridgeId = u->bridgeId;
    req.patPtr = (UINT_PTR)&bridgeId;
    req.patSize = sizeof(INT);
    RunWork(pRet, &req, TRUE);
}

extern "C" void __cdecl Cmd_FlashFindResource(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = -1;
    if (a == NULL || n < 3) return;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    if (u == NULL || u->kind != K_FLASH) return;
    const char* url = a[1].m_pText ? a[1].m_pText : "";
    INT flen = 0;
    const BYTE* find = BinData(a, n, 2, &flen);
    if (find == NULL || flen <= 0) return;

    BYTE* data = NULL;
    INT size = 0;
    if (!FlashReadBytes(u, url, &data, &size)) return;
    pRet->m_int = FindBytes(data, size, find, flen);
    LocalFree((HLOCAL)data);
}

extern "C" void __cdecl Cmd_FlashFindResourceAll(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_TEXT;
    pRet->m_pText = NULL;
    if (a == NULL || n < 3) return;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    if (u == NULL || (u->kind != K_FLASH && u->kind != K_FLASH_PLAYER)) return;
    const char* url = a[1].m_pText ? a[1].m_pText : "";
    INT flen = 0;
    const BYTE* find = BinData(a, n, 2, &flen);
    if (find == NULL || flen <= 0) return;

    BYTE* data = NULL;
    INT size = 0;
    if (!FlashReadBytes(u, url, &data, &size)) return;
    INT cap = 4096;
    char* out = (char*)malloc((size_t)cap);
    if (out == NULL) { LocalFree((HLOCAL)data); return; }
    out[0] = 0;
    INT used = 0, pos = 0, count = 0;
    while (pos <= size - flen && count < 500)
    {
        INT hit = FindBytesFrom(data, size, find, flen, pos);
        if (hit < 0) break;
        char num[24];
        _snprintf_s(num, sizeof(num), _TRUNCATE, "%s%d", count ? "," : "", hit);
        INT add = (INT)strlen(num);
        if (used + add + 1 >= cap) break;
        memcpy(out + used, num, (size_t)add + 1);
        used += add;
        count++;
        pos = hit + flen;
    }
    if (count == 0)
        SetTextResult(pRet, "", 0);
    else
        SetTextResult(pRet, out, used);
    free(out);
    LocalFree((HLOCAL)data);
}

extern "C" void __cdecl Cmd_FlashReplaceResourceAt(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = 0;
    if (a == NULL || n < 5) return;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    if (u == NULL || (u->kind != K_FLASH && u->kind != K_FLASH_PLAYER)) return;
    const char* url = a[1].m_pText ? a[1].m_pText : "";
    INT offset = a[2].m_int;
    INT removeLen = a[3].m_int;
    INT rlen = 0;
    const BYTE* repl = BinData(a, n, 4, &rlen);
    if (repl == NULL) return;

    BYTE* data = NULL;
    INT size = 0;
    if (!FlashReadBytes(u, url, &data, &size)) return;
    INT outSize = 0;
    BYTE* out = ReplaceAtOffset(data, size, offset, removeLen, repl, rlen, &outSize);
    LocalFree((HLOCAL)data);
    if (out == NULL) return;
    if (FlashSendReplace(u, url, out, outSize)) pRet->m_int = 1;
    LocalFree((HLOCAL)out);
}

extern "C" void __cdecl Cmd_FlashReplaceResource(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = 0;
    if (a == NULL || n < 4) return;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    if (u == NULL || u->kind != K_FLASH) return;
    const char* url = a[1].m_pText ? a[1].m_pText : "";
    INT flen = 0, rlen = 0;
    const BYTE* find = BinData(a, n, 2, &flen);
    const BYTE* repl = BinData(a, n, 3, &rlen);
    if (find == NULL || flen <= 0 || repl == NULL) return;
    BOOL all = (n > 4) ? (a[4].m_bool ? TRUE : FALSE) : TRUE;

    BYTE* data = NULL;
    INT size = 0;
    if (!FlashReadBytes(u, url, &data, &size)) return;
    INT outSize = 0, count = 0;
    BYTE* out = ReplaceBytesDyn(data, size, find, flen, repl, rlen, all, &outSize, &count);
    LocalFree((HLOCAL)data);
    if (out == NULL) return;
    if (count > 0)
    {
        if (FlashSendReplace(u, url, out, outSize))
            pRet->m_int = count;
    }
    LocalFree((HLOCAL)out);
}

// type: 0=int32 LE, 1=float32 LE, 2=double LE, 3=int16 LE
extern "C" void __cdecl Cmd_FlashReplaceNumber(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = 0;
    if (a == NULL || n < 5) return;
    CUnit* u = UnitByIds(a[0].m_unit.m_dwFormID, a[0].m_unit.m_dwUnitID);
    if (u == NULL || u->kind != K_FLASH) return;
    const char* url = a[1].m_pText ? a[1].m_pText : "";
    BYTE oldb[8] = { 0 }, newb[8] = { 0 };
    INT len = 4;
    INT type = a[4].m_int;
    if (type == 1)
    {
        FLOAT f = (FLOAT)a[2].m_double; memcpy(oldb, &f, 4);
        f = (FLOAT)a[3].m_double; memcpy(newb, &f, 4);
    }
    else if (type == 2)
    {
        DOUBLE d = a[2].m_double; memcpy(oldb, &d, 8);
        d = a[3].m_double; memcpy(newb, &d, 8);
        len = 8;
    }
    else if (type == 3)
    {
        INT16 s = (INT16)a[2].m_double; memcpy(oldb, &s, 2);
        s = (INT16)a[3].m_double; memcpy(newb, &s, 2);
        len = 2;
    }
    else
    {
        INT32 v = (INT32)a[2].m_double; memcpy(oldb, &v, 4);
        v = (INT32)a[3].m_double; memcpy(newb, &v, 4);
    }

    BYTE* data = NULL;
    INT size = 0;
    if (!FlashReadBytes(u, url, &data, &size)) return;
    INT outSize = 0, count = 0;
    BYTE* out = ReplaceBytesDyn(data, size, oldb, len, newb, len, TRUE, &outSize, &count);
    LocalFree((HLOCAL)data);
    if (out == NULL) return;
    if (count > 0)
    {
        if (FlashSendReplace(u, url, out, outSize))
            pRet->m_int = count;
    }
    LocalFree((HLOCAL)out);
}

extern "C" void __cdecl Cmd_ZlibCompress(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    g_lastCount = 0;
    g_lastError[0] = 0;
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);
    if (data == NULL || size <= 0)
    {
        SetLastErrorGbk("数据为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }
    if (!EnsureZlib())
    {
        SetZlibMissingError();
        SetBinResult(pRet, NULL, 0);
        return;
    }

    ZULong bound = g_zlib.compressBound((ZULong)size);
    if (bound == 0)
        bound = (ZULong)size + (ZULong)(size / 1000) + 64;

    BYTE* out = (BYTE*)malloc((size_t)bound);
    if (out == NULL)
    {
        SetLastErrorGbk("压缩失败：内存不足");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    ZULong outLen = bound;
    int r = g_zlib.compress2(out, &outLen, data, (ZULong)size, 6);
    if (r != ZLIB_OK)
    {
        char msg[192];
        wsprintfA(msg, "zlib 压缩失败（%d）：%s", r, ZlibErrName(r));
        SetLastErrorGbk(msg);
        free(out);
        SetBinResult(pRet, NULL, 0);
        return;
    }

    char ok[192];
    wsprintfA(ok, "zlib %s: %d -> %lu bytes", g_zlib.ver, size, (unsigned long)outLen);
    Trace("  %s", ok);
    g_lastCount = 0;
    g_lastError[0] = 0;
    SetBinResult(pRet, out, (INT)outLen);
    free(out);
}

extern "C" void __cdecl Cmd_ZlibUncompress(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    g_lastCount = 0;
    g_lastError[0] = 0;
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);
    if (data == NULL || size <= 0)
    {
        SetLastErrorGbk("数据为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }
    if (!EnsureZlib())
    {
        SetZlibMissingError();
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BYTE* out = NULL;
    INT outLen = 0;
    int zret = ZLIB_OK;

    // 1) 偏移 0：标准 zlib / gzip / 裸 deflate
    if (LooksLikeZlib(data, size))
        ZlibInflateAt(data, size, 0, 15, &out, &outLen, &zret);
    if (out == NULL && LooksLikeGzip(data, size))
        ZlibInflateAt(data, size, 0, 31, &out, &outLen, &zret);
    if (out == NULL)
        ZlibInflateAt(data, size, 0, -15, &out, &outLen, &zret);

    // 2) 偏移 1..64：自定义头 + zlib/gzip（限制尝试次数，避免异常数据拖慢）
    if (out == NULL)
    {
        INT maxOff = size - 2;
        if (maxOff > 64)
            maxOff = 64;
        int tries = 0;
        for (INT off = 1; off <= maxOff && tries < 16; off++)
        {
            if (LooksLikeZlib(data + off, size - off))
            {
                tries++;
                if (ZlibInflateAt(data + off, size - off, 0, 15, &out, &outLen, &zret))
                    break;
            }
            else if (LooksLikeGzip(data + off, size - off))
            {
                tries++;
                if (ZlibInflateAt(data + off, size - off, 0, 31, &out, &outLen, &zret))
                    break;
            }
        }
        if (out == NULL)
        {
            // 区分“没有找到头”和“找到了但解不开”
            if (tries == 0)
                zret = ZLIB_DATA_ERR;
        }
    }

    if (out == NULL)
    {
        char head[64] = { 0 };
        int pos = 0;
        INT want = size < 8 ? size : 8;
        for (INT i = 0; i < want && pos < 50; i++)
            pos += wsprintfA(head + pos, "%02X ", data[i]);

        char msg[256];
        if (zret == ZLIB_DATA_ERR)
            wsprintfA(msg, "解压失败：不是 zlib/gzip/裸 deflate（头 %s）", head);
        else
            wsprintfA(msg, "解压失败（%d）：%s（头 %s）", zret, ZlibErrName(zret), head);
        SetLastErrorGbk(msg);
        SetBinResult(pRet, NULL, 0);
        return;
    }

    g_lastCount = 0;
    g_lastError[0] = 0;
    SetBinResult(pRet, out, outLen);
    free(out);
}

static INT ParseRegexFlags(const char* s)
{
    INT f = 0;
    for (; s != NULL && *s != 0; s++)
    {
        switch (*s)
        {
        case 'i': case 'I': f |= 1; break;   // 忽略大小写
        case 'm': case 'M': f |= 2; break;   // 多行：^ $ 匹配每行
        case 's': case 'S': f |= 4; break;   // 单行：. 也匹配换行
        case 'x': case 'X': f |= 8; break;   // 忽略模式里的空白
        }
    }
    return f;
}

extern "C" void __cdecl Cmd_RegexReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : NULL;
    const char* pattern = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : NULL;
    const char* replacement = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    const char* flags = (n > 3 && a[3].m_pText != NULL) ? a[3].m_pText : "";

    if (text == NULL || pattern == NULL || pattern[0] == 0)
    {
        SetLastErrorGbk("文本或模式为空");
        SetTextResult(pRet, "", 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 3;
    req.inPtr = (UINT_PTR)text;
    req.inSize = (INT)strlen(text);
    req.patPtr = (UINT_PTR)pattern;
    req.patSize = (INT)strlen(pattern);
    req.repPtr = (UINT_PTR)replacement;
    req.repSize = (INT)strlen(replacement);
    req.regexFlags = ParseRegexFlags(flags);
    RunWork(pRet, &req, FALSE);
}

// 正则提取：把每处匹配（或指定分组）用换行拼成一段文本返回。
extern "C" void __cdecl Cmd_RegexExtract(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : NULL;
    const char* pattern = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : NULL;
    const char* group = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    const char* flags = (n > 3 && a[3].m_pText != NULL) ? a[3].m_pText : "";

    if (text == NULL || pattern == NULL || pattern[0] == 0)
    {
        SetLastErrorGbk("文本或模式为空");
        SetTextResult(pRet, "", 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 5;
    req.inPtr = (UINT_PTR)text;
    req.inSize = (INT)strlen(text);
    req.patPtr = (UINT_PTR)pattern;
    req.patSize = (INT)strlen(pattern);
    req.repPtr = (UINT_PTR)group;
    req.repSize = (INT)strlen(group);
    req.regexFlags = ParseRegexFlags(flags);
    RunWork(pRet, &req, FALSE);
}

extern "C" void __cdecl Cmd_LastError(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    SetTextResult(pRet, g_lastError, (INT)strlen(g_lastError));
}

extern "C" void __cdecl Cmd_LastMatchCount(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    pRet->m_int = g_lastCount;
    pRet->m_dtDataType = SDT_INT;
}

// 诊断：报告字节集两种布局的解读 + 实际采用的前 N 字节十六进制。
extern "C" void __cdecl Cmd_DataHead(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    char out[340];
    int pos = 0;
    out[0] = 0;

    const BYTE* data = NULL;
    INT size = 0;
    INT refA = 0, lenA = 0, refB = 0, lenB = 0;
    BOOL ok = ProbeBin(a, n, 0, &data, &size, &refA, &lenA, &refB, &lenB);

    INT want = (n > 1 && a[1].m_int > 0) ? a[1].m_int : 8;
    if (want > 32)
        want = 32;

    pos += wsprintfA(out + pos, "A(ref=%d,len=%d) B(ref=%d,len=%d) ", refA, lenA, refB, lenB);
    if (!ok)
    {
        pos += wsprintfA(out + pos, "| 无法确定布局");
        SetTextResult(pRet, out, pos);
        return;
    }

    pos += wsprintfA(out + pos, "| 采用len=%d head=", size);
    INT total = size < want ? size : want;
    for (INT i = 0; i < total && pos < 300; i++)
        pos += wsprintfA(out + pos, "%02X ", data[i]);
    SetTextResult(pRet, out, pos);
}
// ---------------------------------------------------------------------------
// WPF_网页访问：模拟浏览器抓取（托管侧 HttpWebRequest）
static INT  g_lastHttpStatus = 0;
static char g_lastHttpError[1024] = { 0 };

static void SetHttpErrorGbk(const char* gbk)
{
    g_lastHttpError[0] = 0;
    if (gbk == NULL || gbk[0] == 0)
        return;
    if (!g_utf8Mode)
    {
        strncpy_s(g_lastHttpError, sizeof(g_lastHttpError), gbk, _TRUNCATE);
        return;
    }
    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(936, 0, gbk, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, g_lastHttpError, sizeof(g_lastHttpError), NULL, NULL);
}

static void SetHttpErrorUtf8(const char* utf8)
{
    g_lastHttpError[0] = 0;
    if (utf8 == NULL || utf8[0] == 0)
        return;
    if (g_utf8Mode)
    {
        strncpy_s(g_lastHttpError, sizeof(g_lastHttpError), utf8, _TRUNCATE);
        return;
    }
    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(936, 0, w, -1, g_lastHttpError, sizeof(g_lastHttpError), NULL, NULL);
}

static void DoWebFetch(PMDATA_INF pRet, const char* url, const char* method,
                       const char* headers, const char* body, const char* cookie,
                       const char* ua, INT timeout)
{
    g_lastHttpStatus = 0;
    g_lastHttpError[0] = 0;

    if (url == NULL || url[0] == 0)
    {
        SetHttpErrorGbk("网址为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 4;
    req.utf8 = g_utf8Mode ? 1 : 0;
    req.inPtr = (UINT_PTR)url;
    req.inSize = (INT)strlen(url);
    req.patPtr = (UINT_PTR)headers;
    req.patSize = (INT)strlen(headers);
    req.repPtr = (UINT_PTR)body;
    req.repSize = (INT)strlen(body);
    req.methodPtr = (UINT_PTR)method;
    req.methodSize = (INT)strlen(method);
    req.cookiePtr = (UINT_PTR)cookie;
    req.cookieSize = (INT)strlen(cookie);
    req.uaPtr = (UINT_PTR)ua;
    req.uaSize = (INT)strlen(ua);
    req.timeoutMs = timeout;

    if (!BridgeWork(&req))
    {
        SetHttpErrorGbk("WPF 桥未就绪（设计期或初始化失败）");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    g_lastHttpStatus = req.count;
    if (req.result != 0)
    {
        if (req.error[0])
            SetHttpErrorUtf8(req.error);
        else
            SetHttpErrorGbk("访问失败");
        SetBinResult(pRet, NULL, 0);
    }
    else
    {
        SetBinResult(pRet, (const void*)req.outPtr, req.outSize);
    }

    if (req.outPtr != 0)
        LocalFree((HLOCAL)req.outPtr);
    req.outPtr = 0;
}

extern "C" void __cdecl Cmd_WebFetch(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* url = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : NULL;
    const char* headers = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : "";
    INT timeout = (n > 2 && a[2].m_int > 0) ? a[2].m_int : 0;
    DoWebFetch(pRet, url, "GET", headers, "", "", "", timeout);
}

extern "C" void __cdecl Cmd_WebFetchEx(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* url = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : NULL;
    const char* method = (n > 1 && a[1].m_pText != NULL && a[1].m_pText[0]) ? a[1].m_pText : "GET";
    const char* headers = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    const char* body = (n > 3 && a[3].m_pText != NULL) ? a[3].m_pText : "";
    const char* cookie = (n > 4 && a[4].m_pText != NULL) ? a[4].m_pText : "";
    const char* ua = (n > 5 && a[5].m_pText != NULL) ? a[5].m_pText : "";
    INT timeout = (n > 6 && a[6].m_int > 0) ? a[6].m_int : 0;
    DoWebFetch(pRet, url, method, headers, body, cookie, ua, timeout);
}

extern "C" void __cdecl Cmd_WebStatus(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    pRet->m_int = g_lastHttpStatus;
    pRet->m_dtDataType = SDT_INT;
}

extern "C" void __cdecl Cmd_WebError(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    SetTextResult(pRet, g_lastHttpError, (INT)strlen(g_lastHttpError));
}

// WPF_拆段文本：把“4 字节段头 + 多段 GBK XML（段间 5 字节二进制标记）”拆成纯文本。
extern "C" void __cdecl Cmd_SplitConfig(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);
    if (data == NULL || size <= 0)
    {
        SetTextResult(pRet, "", 0);
        return;
    }

    int start = 0;
    if (size > 8 && data[0] != '<' && data[4] == '<')
        start = 4;   // 跳过 4 字节段头

    BYTE* buf = (BYTE*)SysAlloc((size_t)size + 4096);
    if (buf == NULL)
    {
        SetTextResult(pRet, "", 0);
        return;
    }

    int o = 0;
    for (int i = start; i < size; )
    {
        if (data[i] == 0x0B && i + 5 < size && data[i + 5] == '<')
        {
            buf[o++] = '\r';
            buf[o++] = '\n';
            i += 5;
            continue;
        }
        buf[o++] = data[i++];
    }
    buf[o] = 0;

    // 洛克 *.config 的正文是 UTF-8：UTF-8 模式原样返回；GBK 模式转成 GBK
    if (g_utf8Mode)
    {
        SetTextResult(pRet, (const char*)buf, o);
        SysFree(buf);
        return;
    }

    int wlen = MultiByteToWideChar(CP_UTF8, 0, (const char*)buf, o, NULL, 0);
    if (wlen <= 0)
    {
        SetTextResult(pRet, "", 0);
        SysFree(buf);
        return;
    }
    WCHAR* w = (WCHAR*)SysAlloc(sizeof(WCHAR) * (wlen + 1));
    if (w == NULL)
    {
        SetTextResult(pRet, "", 0);
        SysFree(buf);
        return;
    }
    MultiByteToWideChar(CP_UTF8, 0, (const char*)buf, o, w, wlen);
    int glen = WideCharToMultiByte(936, 0, w, wlen, NULL, 0, NULL, NULL);
    char* gb = (char*)SysAlloc((size_t)(glen > 0 ? glen : 0) + 1);
    if (gb != NULL)
    {
        WideCharToMultiByte(936, 0, w, wlen, gb, glen, NULL, NULL);
        gb[glen] = 0;
        SetTextResult(pRet, gb, glen);
        SysFree(gb);
    }
    else
    {
        SetTextResult(pRet, "", 0);
    }
    SysFree(w);
    SysFree(buf);
}

// WPF_拆段字节：和 WPF_拆段文本 同样的段头/段间标记处理，但返回字节集，
// 不做任何编码转换。适合“解压 → 去段头 → 按 UTF-8 写出文件”。
extern "C" void __cdecl Cmd_SplitConfigBytes(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);
    if (data == NULL || size <= 0)
    {
        SetBinResult(pRet, NULL, 0);
        return;
    }

    int start = 0;
    if (size > 8 && data[0] != '<' && data[4] == '<')
        start = 4;   // 跳过 4 字节段头

    BYTE* buf = (BYTE*)malloc((size_t)size + 1);
    if (buf == NULL)
    {
        SetLastErrorGbk("拆段失败：内存不足");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    int o = 0;
    int marks = 0;
    for (int i = start; i < size; )
    {
        if (data[i] == 0x0B && i + 5 < size && data[i + 5] == '<')
        {
            buf[o++] = '\r';
            buf[o++] = '\n';
            i += 5;
            marks++;
            continue;
        }
        buf[o++] = data[i++];
    }

    g_lastCount = marks;
    if (marks > 0)
        g_lastError[0] = 0;
    SetBinResult(pRet, buf, o);
    free(buf);
}

// ---------------------------------------------------------------------------
// WPF_写到文件：把字节集写入文件，可选择编码策略。
//
// 为什么需要它：易语言的 写到文件 只是原样写字节，不会把 UTF-8 变成 ANSI。
// 打开后显示 ANSI 乱码，通常是“UTF-8 没有 BOM，编辑器按 ANSI 猜”或
// “数据里还有段头/段间二进制标记”。这个命令可以：
//   模式 0：原样写（二进制安全，不补 BOM、不转换）
//   模式 1：自动（默认）——UTF-8 无 BOM 时补 BOM；UTF-8/UTF-16 已有 BOM 原样；
//           GBK/ASCII 原样
//   模式 2：强制 UTF-8 + BOM
//   模式 3：强制 UTF-8 无 BOM
//   模式 4：强制 ANSI/GBK（UTF-8 → GBK）
static BOOL IsUtf8Bom(const BYTE* p, INT len)
{
    return p != NULL && len >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF;
}

static BOOL IsUtf16Bom(const BYTE* p, INT len)
{
    return p != NULL && len >= 2 &&
           ((p[0] == 0xFF && p[1] == 0xFE) || (p[0] == 0xFE && p[1] == 0xFF));
}

static BOOL HasNonAscii(const BYTE* p, INT len)
{
    for (INT i = 0; i < len; i++)
    {
        if (p[i] >= 0x80)
            return TRUE;
    }
    return FALSE;
}

// 严格判断 UTF-8；有 BOM 时通过 hasBom 返回。
static BOOL IsValidUtf8Bytes(const BYTE* p, INT len, BOOL* hasBom)
{
    if (hasBom) *hasBom = FALSE;
    if (p == NULL || len <= 0)
        return TRUE;

    if (IsUtf8Bom(p, len))
    {
        if (hasBom) *hasBom = TRUE;
        p += 3;
        len -= 3;
    }
    if (len <= 0)
        return TRUE;

    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                               (LPCCH)p, len, NULL, 0) > 0;
}

static BYTE* Utf8ToGbkAlloc(const BYTE* p, INT len, INT* outLen)
{
    if (outLen) *outLen = 0;
    if (p == NULL || len <= 0)
        return NULL;

    if (IsUtf8Bom(p, len))
    {
        p += 3;
        len -= 3;
    }
    if (len <= 0)
        return NULL;

    int wlen = MultiByteToWideChar(CP_UTF8, 0, (LPCCH)p, len, NULL, 0);
    if (wlen <= 0)
        return NULL;

    WCHAR* w = (WCHAR*)malloc(sizeof(WCHAR) * (size_t)wlen);
    if (w == NULL)
        return NULL;
    MultiByteToWideChar(CP_UTF8, 0, (LPCCH)p, len, w, wlen);

    int glen = WideCharToMultiByte(936, 0, w, wlen, NULL, 0, NULL, NULL);
    if (glen <= 0)
    {
        free(w);
        return NULL;
    }

    BYTE* g = (BYTE*)malloc((size_t)glen);
    if (g == NULL)
    {
        free(w);
        return NULL;
    }
    WideCharToMultiByte(936, 0, w, wlen, (LPSTR)g, glen, NULL, NULL);
    free(w);

    if (outLen) *outLen = glen;
    return g;
}

// E 的文本参数按当前编码模式（UTF-8 / GBK）转成 Unicode 路径。
static WCHAR* TextToWideAlloc(const char* s)
{
    if (s == NULL || s[0] == 0)
        return NULL;
    UINT cp = g_utf8Mode ? CP_UTF8 : 936;
    int n = MultiByteToWideChar(cp, 0, s, -1, NULL, 0);
    if (n <= 0)
        return NULL;
    WCHAR* w = (WCHAR*)malloc(sizeof(WCHAR) * (size_t)n);
    if (w == NULL)
        return NULL;
    MultiByteToWideChar(cp, 0, s, -1, w, n);
    return w;
}

static BOOL WriteAllBytesW(const WCHAR* path, const BYTE* data, INT len,
                           char* err, size_t errCap)
{
    // 杀毒软件/索引器偶尔会短暂占用刚写过的文件，导致 CREATE_ALWAYS 报
    // ERROR_ACCESS_DENIED / ERROR_SHARING_VIOLATION；重试几次即可。
    HANDLE h = INVALID_HANDLE_VALUE;
    DWORD lastErr = 0;
    for (int attempt = 0; attempt < 20; attempt++)
    {
        h = CreateFileW(path, GENERIC_WRITE,
                        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                        NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h != INVALID_HANDLE_VALUE)
            break;

        lastErr = GetLastError();
        if (lastErr != ERROR_ACCESS_DENIED && lastErr != ERROR_SHARING_VIOLATION)
            break;
        Sleep(50);
    }
    if (h == INVALID_HANDLE_VALUE)
    {
        _snprintf_s(err, errCap, _TRUNCATE, "创建文件失败（GetLastError=%lu）",
                    (unsigned long)lastErr);
        return FALSE;
    }

    INT left = len;
    const BYTE* p = data;
    while (left > 0)
    {
        DWORD chunk = (DWORD)(left > 1024 * 1024 ? 1024 * 1024 : left);
        DWORD written = 0;
        if (!WriteFile(h, p, chunk, &written, NULL) || written == 0)
        {
            _snprintf_s(err, errCap, _TRUNCATE, "写入文件失败（GetLastError=%lu）",
                        (unsigned long)GetLastError());
            CloseHandle(h);
            return FALSE;
        }
        p += written;
        left -= (INT)written;
    }

    CloseHandle(h);
    return TRUE;
}

extern "C" void __cdecl Cmd_WriteFileBytes(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    g_lastCount = 0;
    g_lastError[0] = 0;
    pRet->m_dtDataType = SDT_INT;
    pRet->m_int = 0;

    const char* path = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : NULL;
    if (path == NULL || path[0] == 0)
    {
        SetLastErrorGbk("路径为空");
        return;
    }
    if (n <= 1 || a[1].m_pBin == NULL)
    {
        SetLastErrorGbk("数据为空");
        return;
    }

    INT size = 0;
    const BYTE* data = BinData(a, n, 1, &size);
    if (data == NULL)
        size = 0;

    INT mode = (n > 2 && a[2].m_int >= 0) ? a[2].m_int : 1;

    WCHAR* wpath = TextToWideAlloc(path);
    if (wpath == NULL)
    {
        SetLastErrorGbk("路径编码转换失败");
        return;
    }

    const BYTE* out = data;
    INT outLen = size;
    BYTE* temp = NULL;

    if (mode == 1)   // 自动
    {
        BOOL hasBom = FALSE;
        BOOL valid = IsValidUtf8Bytes(data, size, &hasBom);
        // 原始 config 是「4 字节段头 + UTF-8 XML + 5 字节段间标记」，整段不是
        // 合法 UTF-8（段头/标记是二进制），但内容确实是 UTF-8 文本。识别这种
        // 结构后也补 BOM，让编辑器按 UTF-8 打开；写回游戏请用模式 0。
        BOOL looksLikeSegment = (size > 8 && data != NULL &&
                                 data[0] != '<' && data[4] == '<');
        if (hasBom || IsUtf16Bom(data, size))
        {
            // 已有 BOM，原样
        }
        else if ((valid && HasNonAscii(data, size)) || (!valid && looksLikeSegment))
        {
            temp = (BYTE*)malloc((size_t)size + 3);
            if (temp == NULL)
            {
                free(wpath);
                SetLastErrorGbk("写入文件失败：内存不足");
                return;
            }
            temp[0] = 0xEF;
            temp[1] = 0xBB;
            temp[2] = 0xBF;
            if (size > 0)
                memcpy(temp + 3, data, (size_t)size);
            out = temp;
            outLen = size + 3;
        }
    }
    else if (mode == 2)   // 强制 UTF-8 BOM
    {
        if (!IsUtf8Bom(data, size))
        {
            temp = (BYTE*)malloc((size_t)size + 3);
            if (temp == NULL)
            {
                free(wpath);
                SetLastErrorGbk("写入文件失败：内存不足");
                return;
            }
            temp[0] = 0xEF;
            temp[1] = 0xBB;
            temp[2] = 0xBF;
            if (size > 0)
                memcpy(temp + 3, data, (size_t)size);
            out = temp;
            outLen = size + 3;
        }
    }
    else if (mode == 3)   // 强制 UTF-8 无 BOM
    {
        if (IsUtf8Bom(data, size))
        {
            out = data + 3;
            outLen = size - 3;
        }
    }
    else if (mode == 4)   // 强制 ANSI/GBK
    {
        BOOL hasBom = FALSE;
        if (size > 0 && (IsUtf8Bom(data, size) || IsValidUtf8Bytes(data, size, &hasBom)))
        {
            INT glen = 0;
            temp = Utf8ToGbkAlloc(data, size, &glen);
            if (temp == NULL)
            {
                free(wpath);
                SetLastErrorGbk("UTF-8 转 GBK 失败");
                return;
            }
            out = temp;
            outLen = glen;
        }
    }

    char err[256] = { 0 };
    BOOL ok = WriteAllBytesW(wpath, out, outLen, err, sizeof(err));
    if (ok)
    {
        pRet->m_int = 1;
        g_lastError[0] = 0;
    }
    else
    {
        SetLastErrorGbk(err[0] ? err : "写入文件失败");
    }

    if (temp != NULL)
        free(temp);
    free(wpath);
}

// ---------------------------------------------------------------------------
// 傻瓜式“占位符”文本操作：模板里用【】标出要处理的部分（也支持 {{}} / [[]]）
typedef struct
{
    const char* pre;
    size_t      preLen;
    const char* post;
    size_t      postLen;
} ContentTemplate;

static BOOL ParseContentTemplate(const char* tpl, ContentTemplate* ct)
{
    // 占位符：中文【】、ASCII {{}}、[[]]；GBK / UTF-8 两种字节形式都认
    static const char* marks[] = { "\xA1\xBE\xA1\xBF", "\xE3\x80\x90\xE3\x80\x91", "{{}}", "[[]]" };
    if (tpl == NULL || ct == NULL)
        return FALSE;
    for (int i = 0; i < 4; i++)
    {
        const char* m = strstr(tpl, marks[i]);
        if (m != NULL)
        {
            ct->pre = tpl;
            ct->preLen = (size_t)(m - tpl);
            ct->post = m + strlen(marks[i]);
            ct->postLen = strlen(ct->post);
            return TRUE;
        }
    }
    return FALSE;
}

extern "C" void __cdecl Cmd_ContentGetAll(PMDATA_INF, INT, PMDATA_INF);
extern "C" void __cdecl Cmd_ContentGet(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : "";
    const char* tpl = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : "";
    INT index = (n > 2 && a[2].m_int >= 0) ? a[2].m_int : 1;   // 0=全部，>0=第N个

    ContentTemplate ct;
    if (!ParseContentTemplate(tpl, &ct))
    {
        SetLastErrorGbk("模板里没有占位符（用【】标出要取的部分，例如 name=\"【】\"）");
        SetTextResult(pRet, "", 0);
        return;
    }

    if (index == 0)
    {
        Cmd_ContentGetAll(pRet, n, a);   // 序号 0 = 全部
        return;
    }
    const char* p = text;
    INT found = 0;
    while (p != NULL && *p != 0)
    {
        const char* s = strstr(p, ct.pre);
        if (s == NULL)
            break;
        size_t astart = (size_t)(s - text) + ct.preLen;
        const char* e = ct.postLen ? strstr(text + astart, ct.post) : NULL;
        size_t bend = e ? (size_t)(e - text) : strlen(text);
        if (++found == index)
        {
            SetTextResult(pRet, text + astart, (INT)(bend - astart));
            g_lastCount = found;
            return;
        }
        p = (ct.postLen && e != NULL) ? e + ct.postLen : NULL;
    }

    g_lastCount = 0;
    SetLastErrorGbk("没有找到匹配的模板");
    SetTextResult(pRet, "", 0);
}

extern "C" void __cdecl Cmd_ContentGetAll(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : "";
    const char* tpl = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : "";
    size_t len = strlen(text);

    ContentTemplate ct;
    if (!ParseContentTemplate(tpl, &ct))
    {
        SetLastErrorGbk("模板里没有占位符（用【】标出要取的部分）");
        SetTextResult(pRet, "", 0);
        return;
    }

    char* buf = (char*)SysAlloc(len * 2 + 32);
    if (buf == NULL)
    {
        SetTextResult(pRet, "", 0);
        return;
    }
    size_t o = 0;
    INT found = 0;
    const char* p = text;
    while (p != NULL && *p != 0)
    {
        const char* s = strstr(p, ct.pre);
        if (s == NULL)
            break;
        size_t astart = (size_t)(s - text) + ct.preLen;
        const char* e = ct.postLen ? strstr(text + astart, ct.post) : NULL;
        size_t bend = e ? (size_t)(e - text) : len;
        if (found > 0)
        {
            buf[o++] = '\r';
            buf[o++] = '\n';
        }
        size_t seg = bend - astart;
        memcpy(buf + o, text + astart, seg);
        o += seg;
        found++;
        p = (ct.postLen && e != NULL) ? e + ct.postLen : NULL;
    }
    buf[o] = 0;
    g_lastCount = found;
    if (found == 0)
        SetLastErrorGbk("没有找到匹配的模板");
    SetTextResult(pRet, buf, (INT)o);
    SysFree(buf);
}

extern "C" void __cdecl Cmd_ContentReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 0 && a[0].m_pText != NULL) ? a[0].m_pText : "";
    const char* tpl = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : "";
    const char* value = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    INT times = (n > 3 && a[3].m_int > 0) ? a[3].m_int : 0;   // 0=全部
    size_t len = strlen(text);
    size_t vlen = strlen(value);

    ContentTemplate ct;
    if (!ParseContentTemplate(tpl, &ct))
    {
        SetLastErrorGbk("模板里没有占位符（用【】标出要替换的部分，例如 name=\"【】\"）");
        SetTextResult(pRet, text, (INT)len);
        return;
    }

    // 先数一遍，确定输出上限
    INT occ = 0;
    const char* p = text;
    while (p != NULL && *p != 0)
    {
        const char* s = strstr(p, ct.pre);
        if (s == NULL)
            break;
        size_t astart = (size_t)(s - text) + ct.preLen;
        const char* e = ct.postLen ? strstr(text + astart, ct.post) : NULL;
        occ++;
        p = (ct.postLen && e != NULL) ? e + ct.postLen : NULL;
    }
    INT limit = (times > 0 && times < occ) ? times : occ;

    char* buf = (char*)SysAlloc(len + (size_t)limit * vlen + 32);
    if (buf == NULL)
    {
        SetTextResult(pRet, "", 0);
        return;
    }

    size_t o = 0;
    size_t copied = 0;
    INT done = 0;
    p = text;
    while (p != NULL && *p != 0 && done < limit)
    {
        const char* s = strstr(p, ct.pre);
        if (s == NULL)
            break;
        size_t preStart = (size_t)(s - text);
        size_t astart = preStart + ct.preLen;
        const char* e = ct.postLen ? strstr(text + astart, ct.post) : NULL;
        size_t bend = e ? (size_t)(e - text) : len;
        memcpy(buf + o, text + copied, preStart + ct.preLen - copied);
        o += preStart + ct.preLen - copied;
        memcpy(buf + o, value, vlen);
        o += vlen;
        copied = bend;
        done++;
        p = (ct.postLen && e != NULL) ? e + ct.postLen : NULL;
        if (ct.postLen == 0)
            break;
    }
    memcpy(buf + o, text + copied, len - copied);
    o += len - copied;
    buf[o] = 0;

    g_lastCount = done;
    if (done == 0)
        SetLastErrorGbk("没有找到匹配的模板");
    SetTextResult(pRet, buf, (INT)o);
    SysFree(buf);
}
static const BYTE* FindBytes(const BYTE* hay, size_t hlen, const char* needle, size_t nlen)
{
    if (needle == NULL || nlen == 0 || hlen < nlen)
        return NULL;
    for (size_t i = 0; i + nlen <= hlen; i++)
    {
        if (hay[i] == (BYTE)needle[0] && memcmp(hay + i, needle, nlen) == 0)
            return hay + i;
    }
    return NULL;
}
// 字节集替换：用「前标签字节集 + 后标签字节集」定位，替换两者之间的内容。
// 全部按字节处理：标签/新值都由调用方决定编码（UTF-8 场景直接传 转换为UTF8 的结果）。
extern "C" void __cdecl Cmd_BinReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);

    INT preLen = 0, postLen = 0, vlen = 0;
    const BYTE* pre = BinData(a, n, 1, &preLen);
    const BYTE* post = BinData(a, n, 2, &postLen);
    const BYTE* value = BinData(a, n, 3, &vlen);
    INT times = (n > 4 && a[4].m_int > 0) ? a[4].m_int : 0;   // 0=全部

    if (data == NULL || size <= 0)
    {
        SetLastErrorGbk("字节集为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }
    if (pre == NULL || preLen <= 0)
    {
        SetLastErrorGbk("前标签为空");
        SetBinResult(pRet, data, size);
        return;
    }

    // 第一遍：数出“前标签 + 后面能找到后标签”的组数
    INT occ = 0;
    size_t pos = 0;
    while (pos < (size_t)size)
    {
        const BYTE* s = FindBytes(data + pos, (size_t)size - pos, (const char*)pre, (size_t)preLen);
        if (s == NULL)
            break;
        size_t astart = (size_t)(s - data) + (size_t)preLen;
        if (astart > (size_t)size)
            break;
        const BYTE* e = (postLen > 0)
            ? FindBytes(data + astart, (size_t)size - astart, (const char*)post, (size_t)postLen)
            : NULL;
        if (postLen > 0 && e == NULL)
            break;                       // 前标签有了但后标签找不到：不再替换
        occ++;
        pos = (postLen > 0) ? (size_t)(e - data) + (size_t)postLen : (size_t)size;
    }

    if (occ == 0)
    {
        SetLastErrorGbk("没有找到匹配的前后标签");
        g_lastCount = 0;
        SetBinResult(pRet, data, size);   // 原样返回
        return;
    }

    INT limit = (times > 0 && times < occ) ? times : occ;
    BYTE* out = (BYTE*)SysAlloc((size_t)size + (size_t)limit * (size_t)vlen + 32);
    if (out == NULL)
    {
        SetBinResult(pRet, NULL, 0);
        return;
    }

    size_t o = 0;
    size_t copied = 0;
    INT done = 0;
    pos = 0;
    while (pos < (size_t)size && done < limit)
    {
        const BYTE* s = FindBytes(data + pos, (size_t)size - pos, (const char*)pre, (size_t)preLen);
        if (s == NULL)
            break;
        size_t preStart = (size_t)(s - data);
        size_t astart = preStart + (size_t)preLen;
        const BYTE* e = (postLen > 0)
            ? FindBytes(data + astart, (size_t)size - astart, (const char*)post, (size_t)postLen)
            : NULL;
        if (postLen > 0 && e == NULL)
            break;                       // 后标签找不到：剩下的原样保留

        size_t postStart = (postLen > 0) ? (size_t)(e - data) : (size_t)size;

        memcpy(out + o, data + copied, preStart + (size_t)preLen - copied);
        o += preStart + (size_t)preLen - copied;
        if (vlen > 0 && value != NULL)
        {
            memcpy(out + o, value, (size_t)vlen);
            o += (size_t)vlen;
        }
        copied = postStart;
        done++;
        pos = (postLen > 0) ? postStart + (size_t)postLen : (size_t)size;
    }
    memcpy(out + o, data + copied, (size_t)size - copied);
    o += (size_t)size - copied;

    g_lastCount = done;
    if (done == 0)
        SetLastErrorGbk("没有找到匹配的前后标签");
    SetBinResult(pRet, out, (INT)o);
    SysFree(out);
}

// ---------------------------------------------------------------------------
// WPF_字节集批量替换：一次最多 10 组“查找/替换”，纯字节处理，不做任何编码转换。
//
// 查找串支持通配符：
//   *      任意字节序列（尽量短；在结尾时匹配到数据末尾）
//   ?      任意一个字节
//   \* \? \\   匹配字面量 * ? \
// 替换串支持：
//   $1..$9  第 1..9 个 * 捕获到的内容
//   $0      整段匹配
//   $$      字面量 $
// 规则按 1 → 10 顺序执行，前一条的输出作为后一条的输入；空查找串自动跳过。
#define BR_MAX_RULES 10
#define BR_MAX_PAT   256
#define BR_MAX_SEGS  64
#define BR_MAX_CAPS  10

typedef struct BrSeg
{
    int  start;
    int  len;
    BOOL hasQ;
} BrSeg;

typedef struct BrRule
{
    BYTE        pat[BR_MAX_PAT];
    BYTE        kind[BR_MAX_PAT];    // 0=普通字节 1=? 2=*
    int         patLen;
    BrSeg       segs[BR_MAX_SEGS];
    int         segCount;
    BOOL        literal;
    const BYTE* rep;
    INT         repLen;
} BrRule;

typedef struct BrCaps
{
    const BYTE* p[BR_MAX_CAPS];
    int         len[BR_MAX_CAPS];
    BOOL        valid[BR_MAX_CAPS];
} BrCaps;

typedef struct BrBuf
{
    BYTE*  p;
    size_t len;
    size_t cap;
} BrBuf;

static BOOL BrReserve(BrBuf* b, size_t need)
{
    if (need <= b->cap)
        return TRUE;
    if (need > (size_t)512 * 1024 * 1024)
        return FALSE;

    size_t cap = b->cap ? b->cap : 256;
    while (cap < need)
    {
        size_t next = cap * 2;
        if (next < cap || next > (size_t)512 * 1024 * 1024)
        {
            cap = need;
            break;
        }
        cap = next;
    }

    BYTE* q = (BYTE*)realloc(b->p, cap);
    if (q == NULL)
        return FALSE;
    b->p = q;
    b->cap = cap;
    return TRUE;
}

static BOOL BrAppend(BrBuf* b, const void* data, size_t len)
{
    if (len == 0)
        return TRUE;
    if (!BrReserve(b, b->len + len))
        return FALSE;
    memcpy(b->p + b->len, data, len);
    b->len += len;
    return TRUE;
}

static void BrFree(BrBuf* b)
{
    free(b->p);
    b->p = NULL;
    b->len = 0;
    b->cap = 0;
}

static BOOL BrParsePattern(const BYTE* src, INT len, BrRule* r)
{
    r->patLen = 0;
    r->segCount = 0;
    r->literal = TRUE;

    for (INT i = 0; i < len; )
    {
        BYTE c = src[i];

        if (c == '\\' && i + 1 < len &&
            (src[i + 1] == '*' || src[i + 1] == '?' || src[i + 1] == '\\'))
        {
            c = src[i + 1];
            i += 2;
        }
        else if (c == '*')
        {
            i++;
            if (r->patLen > 0 && r->kind[r->patLen - 1] == 2)
                continue;
            if (r->patLen >= BR_MAX_PAT)
                return FALSE;
            r->pat[r->patLen] = 0;
            r->kind[r->patLen] = 2;
            r->patLen++;
            r->literal = FALSE;
            continue;
        }
        else if (c == '?')
        {
            i++;
            if (r->patLen >= BR_MAX_PAT)
                return FALSE;
            r->pat[r->patLen] = 0;
            r->kind[r->patLen] = 1;
            r->patLen++;
            r->literal = FALSE;
            continue;
        }
        else
        {
            i++;
        }

        if (r->patLen >= BR_MAX_PAT)
            return FALSE;
        r->pat[r->patLen] = c;
        r->kind[r->patLen] = 0;
        r->patLen++;
    }

    int segStart = 0;
    for (int i = 0; i <= r->patLen; i++)
    {
        if (i == r->patLen || r->kind[i] == 2)
        {
            if (r->segCount >= BR_MAX_SEGS)
                return FALSE;
            BrSeg* sg = &r->segs[r->segCount];
            sg->start = segStart;
            sg->len = i - segStart;
            sg->hasQ = FALSE;
            for (int k = segStart; k < i; k++)
            {
                if (r->kind[k] == 1)
                {
                    sg->hasQ = TRUE;
                    break;
                }
            }
            r->segCount++;
            segStart = i + 1;
        }
    }

    return r->patLen > 0;
}

static BOOL BrSegAt(const BrRule* r, const BrSeg* sg, const BYTE* data, INT len, int pos)
{
    if (sg->len == 0)
        return TRUE;
    if (pos < 0 || pos > len - sg->len)
        return FALSE;

    for (int i = 0; i < sg->len; i++)
    {
        if (r->kind[sg->start + i] == 0 && data[pos + i] != r->pat[sg->start + i])
            return FALSE;
    }
    return TRUE;
}

static int BrFindSeg(const BrRule* r, const BrSeg* sg, const BYTE* data, INT len, int from)
{
    if (sg->len == 0)
        return from;
    if (from < 0)
        from = 0;
    if (from > len - sg->len)
        return -1;

    if (!sg->hasQ)
    {
        const BYTE* p = FindBytes(data + from, (size_t)(len - from),
                                  (const char*)(r->pat + sg->start), (size_t)sg->len);
        return p ? (int)(p - data) : -1;
    }

    int anchor = -1;
    for (int i = 0; i < sg->len; i++)
    {
        if (r->kind[sg->start + i] == 0)
        {
            anchor = i;
            break;
        }
    }
    if (anchor < 0)
        return from;    // 整段都是 ?

    int pos = from;
    while (pos <= len - sg->len)
    {
        const BYTE* hit = (const BYTE*)memchr(data + pos + anchor,
                                              r->pat[sg->start + anchor],
                                              (size_t)(len - (pos + anchor)));
        if (hit == NULL)
            return -1;
        int cand = (int)(hit - data) - anchor;
        if (cand < pos)
        {
            pos++;
            continue;
        }
        if (BrSegAt(r, sg, data, len, cand))
            return cand;
        pos = cand + 1;
    }
    return -1;
}

static BOOL BrMatchFrom(const BrRule* r, int segIndex, const BYTE* data, INT len,
                        int dpos, int* outEnd, BrCaps* caps)
{
    if (segIndex >= r->segCount)
    {
        *outEnd = dpos;
        return TRUE;
    }

    const BrSeg* sg = &r->segs[segIndex];
    if (segIndex == 0)
    {
        if (!BrSegAt(r, sg, data, len, dpos))
            return FALSE;
        return BrMatchFrom(r, 1, data, len, dpos + sg->len, outEnd, caps);
    }

    // 位于第 segIndex 段前的 *，对应 $segIndex（1 基）
    int cap = segIndex;
    if (segIndex == r->segCount - 1 && sg->len == 0)
    {
        if (cap < BR_MAX_CAPS)
        {
            caps->p[cap] = data + dpos;
            caps->len[cap] = len - dpos;
            caps->valid[cap] = TRUE;
        }
        *outEnd = len;
        return TRUE;
    }

    int q = dpos;
    while (q <= len)
    {
        int found = BrFindSeg(r, sg, data, len, q);
        if (found < 0)
            return FALSE;
        if (cap < BR_MAX_CAPS)
        {
            caps->p[cap] = data + dpos;
            caps->len[cap] = found - dpos;
            caps->valid[cap] = TRUE;
        }
        if (BrMatchFrom(r, segIndex + 1, data, len, found + sg->len, outEnd, caps))
            return TRUE;
        q = found + 1;
    }
    return FALSE;
}

static BOOL BrTryMatchAt(const BrRule* r, const BYTE* data, INT len, int pos,
                         int* outStart, int* outEnd, BrCaps* caps)
{
    ZeroMemory(caps, sizeof(*caps));
    int end = -1;
    if (!BrMatchFrom(r, 0, data, len, pos, &end, caps))
        return FALSE;

    caps->p[0] = data + pos;
    caps->len[0] = end - pos;
    caps->valid[0] = TRUE;
    *outStart = pos;
    *outEnd = end;
    return TRUE;
}

static BOOL BrFindMatch(const BrRule* r, const BYTE* data, INT len, int start,
                        int* outStart, int* outEnd, BrCaps* caps)
{
    if (start < 0)
        start = 0;
    if (start > len)
        return FALSE;

    if (r->literal)
    {
        const BYTE* p = FindBytes(data + start, (size_t)(len - start),
                                  (const char*)r->pat, (size_t)r->patLen);
        if (p == NULL)
            return FALSE;
        ZeroMemory(caps, sizeof(*caps));
        *outStart = (int)(p - data);
        *outEnd = *outStart + r->patLen;
        caps->p[0] = p;
        caps->len[0] = r->patLen;
        caps->valid[0] = TRUE;
        return TRUE;
    }

    // 以 * 开头的模式：起始 * 可以吃掉任意前缀，所以从 start 试一次即可；
    // 失败时后面的起点只会更短，不可能成功（也避免 *(不存在) 的 O(n²) 扫描）。
    if (r->segCount > 0 && r->segs[0].len == 0)
    {
        int ms = 0, me = 0;
        if (BrTryMatchAt(r, data, len, start, &ms, &me, caps))
        {
            *outStart = ms;
            *outEnd = me;
            return TRUE;
        }
        return FALSE;
    }

    // 第一段有普通字节时用它做锚点，避免逐字节尝试。
    int litPos = -1;
    int litOff = 0;
    if (r->segCount > 0 && r->segs[0].len > 0)
    {
        const BrSeg* sg = &r->segs[0];
        for (int i = 0; i < sg->len; i++)
        {
            if (r->kind[sg->start + i] == 0)
            {
                litPos = sg->start + i;
                litOff = i;
                break;
            }
        }
    }

    if (litPos >= 0)
    {
        int scan = start + litOff;
        while (scan <= len)
        {
            const BYTE* hit = (const BYTE*)memchr(data + scan, r->pat[litPos],
                                                  (size_t)(len - scan));
            if (hit == NULL)
                return FALSE;
            int cand = (int)(hit - data) - litOff;
            if (cand >= start)
            {
                int ms = 0, me = 0;
                if (BrTryMatchAt(r, data, len, cand, &ms, &me, caps))
                {
                    *outStart = ms;
                    *outEnd = me;
                    return TRUE;
                }
            }
            scan = (int)(hit - data) + 1;
        }
        return FALSE;
    }

    for (int pos = start; pos <= len; pos++)
    {
        int ms = 0, me = 0;
        if (BrTryMatchAt(r, data, len, pos, &ms, &me, caps))
        {
            *outStart = ms;
            *outEnd = me;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL BrExpand(BrBuf* out, const BYTE* rep, INT repLen, const BrCaps* caps)
{
    // 普通字节按“整段”追加，避免大替换串逐字节调用。
    INT run = 0;
    for (INT i = 0; i < repLen; )
    {
        if (rep[i] != '$' || i + 1 >= repLen)
        {
            i++;
            continue;
        }

        if (i > run && !BrAppend(out, rep + run, (size_t)(i - run)))
            return FALSE;

        BYTE n = rep[i + 1];
        if (n == '$')
        {
            BYTE d = '$';
            if (!BrAppend(out, &d, 1))
                return FALSE;
            i += 2;
        }
        else if (n == '0' || (n >= '1' && n <= '9'))
        {
            int idx = (n == '0') ? 0 : (n - '0');
            if (idx < BR_MAX_CAPS && caps->valid[idx] && caps->len[idx] > 0)
            {
                if (!BrAppend(out, caps->p[idx], (size_t)caps->len[idx]))
                    return FALSE;
            }
            i += 2;
        }
        else
        {
            BYTE d = '$';
            if (!BrAppend(out, &d, 1))
                return FALSE;
            i++;    // 只吃掉 $，后面的字符留给下一段
        }
        run = i;
    }

    if (run < repLen && !BrAppend(out, rep + run, (size_t)(repLen - run)))
        return FALSE;
    return TRUE;
}

static BOOL BrApplyRule(const BrBuf* src, const BrRule* r, INT times,
                        BrBuf* dst, INT* count)
{
    dst->len = 0;
    if (!BrReserve(dst, src->len + 64))
        return FALSE;

    size_t last = 0;
    int pos = 0;
    INT done = 0;

    while (pos <= (int)src->len)
    {
        if (times > 0 && done >= times)
            break;

        int ms = 0, me = 0;
        BrCaps caps;
        if (!BrFindMatch(r, src->p, (INT)src->len, pos, &ms, &me, &caps))
            break;

        if (me < ms || ms < 0 || me > (int)src->len || (size_t)ms < last)
            break;

        if (!BrAppend(dst, src->p + last, (size_t)ms - last))
            return FALSE;
        if (!BrExpand(dst, r->rep, r->repLen, &caps))
            return FALSE;
        done++;
        last = (size_t)me;

        if (me > ms)
        {
            pos = me;
        }
        else
        {
            if ((size_t)ms < src->len)
            {
                if (!BrAppend(dst, src->p + ms, 1))
                    return FALSE;
                last = (size_t)ms + 1;
                pos = ms + 1;
            }
            else
            {
                pos = ms + 1;
            }
        }
    }

    if (!BrAppend(dst, src->p + last, src->len - last))
        return FALSE;

    *count = done;
    return TRUE;
}

extern "C" void __cdecl Cmd_BinReplaceBatch(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    g_lastCount = 0;
    g_lastError[0] = 0;
    INT size = 0;
    const BYTE* data = BinData(a, n, 0, &size);
    if (data == NULL || size <= 0)
    {
        SetLastErrorGbk("字节集为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BrRule rules[BR_MAX_RULES];
    ZeroMemory(rules, sizeof(rules));
    int ruleCount = 0;

    for (int i = 0; i < BR_MAX_RULES; i++)
    {
        int pi = 1 + i * 2;
        int ri = pi + 1;
        INT plen = 0;
        INT rlen = 0;
        const BYTE* pat = BinData(a, n, pi, &plen);
        if (pat == NULL || plen <= 0)
            continue;

        const BYTE* rep = BinData(a, n, ri, &rlen);
        if (rep == NULL)
            rlen = 0;

        BrRule* r = &rules[ruleCount];
        if (!BrParsePattern(pat, plen, r))
        {
            SetLastErrorGbk("查找串太长（最多 256 字节）");
            SetBinResult(pRet, data, size);
            return;
        }
        r->rep = rep;
        r->repLen = rlen;
        ruleCount++;
    }

    if (ruleCount == 0)
    {
        SetLastErrorGbk("没有填写任何查找规则");
        SetBinResult(pRet, data, size);
        return;
    }

    INT times = (n > 21 && a[21].m_int > 0) ? a[21].m_int : 0;

    BrBuf cur, next;
    ZeroMemory(&cur, sizeof(cur));
    ZeroMemory(&next, sizeof(next));
    if (!BrAppend(&cur, data, (size_t)size))
    {
        SetLastErrorGbk("替换失败：内存不足");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    INT total = 0;
    for (int i = 0; i < ruleCount; i++)
    {
        INT one = 0;
        if (!BrApplyRule(&cur, &rules[i], times, &next, &one))
        {
            BrFree(&cur);
            BrFree(&next);
            SetLastErrorGbk("替换失败：内存不足");
            SetBinResult(pRet, NULL, 0);
            return;
        }

        BrBuf tmp = cur;
        cur = next;
        next = tmp;
        next.len = 0;
        total += one;
    }

    g_lastCount = total;
    if (total == 0)
        SetLastErrorGbk("没有找到匹配内容");
    else
        g_lastError[0] = 0;

    SetBinResult(pRet, cur.p, (INT)cur.len);
    BrFree(&cur);
    BrFree(&next);
}

// 自检：不返回文本/字节集，避免受分配影响。bit0=有回调 bit1=可分配内存 bit8..15=构建号低8位
extern "C" void __cdecl Cmd_SelfCheck(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    INT v = 0;
    if (g_notifySys != NULL)
        v |= 1;
    void* probe = SysAlloc(16);
    if (probe != NULL)
    {
        v |= 2;
        SysFree(probe);
    }
    v |= ((ELWP_BUILD & 0xFF) << 8);
    pRet->m_int = v;
    pRet->m_dtDataType = SDT_INT;
}

// 自检2：返回最近一次文本分配操作的指针（0=失败）
extern "C" void __cdecl Cmd_SelfCheckPtr(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    (void)n; (void)a;
    void* probe = SysAlloc(64);
    pRet->m_int = (INT)(INT_PTR)probe;
    pRet->m_dtDataType = SDT_INT;
    if (probe != NULL)
        SysFree(probe);
}