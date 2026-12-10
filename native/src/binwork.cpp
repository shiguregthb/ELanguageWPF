// ELanguageWPF - zlib 压缩/解压 + 正则替换（全局命令）
//
// 输入输出都直接走指针（E 程序里本来就是大块内存），不经过 4KB 桥接文本，
// 所以 10-20MB 文本也能处理。真正的计算在托管侧（.NET）。
#include "elwp.h"

#include <string.h>

static char g_lastError[1024] = { 0 };
static INT  g_lastCount = 0;

// UTF-8 -> E 当前文本编码（UTF-8 模式下直接拷贝，GBK 模式下转换）
static void SetLastErrorText(const char* utf8)
{
    if (g_utf8Mode)
    {
        strncpy_s(g_lastError, sizeof(g_lastError), utf8 ? utf8 : "", _TRUNCATE);
        return;
    }

    g_lastError[0] = 0;
    if (utf8 == NULL || utf8[0] == 0)
        return;

    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(936, 0, w, -1, g_lastError, sizeof(g_lastError), NULL, NULL);
}

// 字节集数据：m_pBin 指向 [INT 引用计数][INT 长度][数据]
static const BYTE* BinData(PMDATA_INF a, INT n, INT i, INT* sizeOut)
{
    if (sizeOut != NULL)
        *sizeOut = 0;
    if (a == NULL || n <= i)
        return NULL;
    LPBYTE header = a[i].m_pBin;
    if (header == NULL)
        return NULL;
    INT size = *(INT*)(header + sizeof(INT));
    if (size <= 0)
        return NULL;
    if (sizeOut != NULL)
        *sizeOut = size;
    return header + sizeof(INT) * 2;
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
        SetLastErrorText("WPF 桥未就绪（设计期或初始化失败）");
        if (asBin) SetBinResult(pRet, NULL, 0);
        else SetTextResult(pRet, "", 0);
        return;
    }

    g_lastCount = req->count;
    if (req->result != 0)
    {
        SetLastErrorText(req->error[0] ? req->error : "处理失败");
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

extern "C" void __cdecl Cmd_ZlibCompress(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 1, &size);
    if (data == NULL)
    {
        SetLastErrorText("数据为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 1;
    req.inPtr = (UINT_PTR)data;
    req.inSize = size;
    RunWork(pRet, &req, TRUE);
}

extern "C" void __cdecl Cmd_ZlibUncompress(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 1, &size);
    if (data == NULL)
    {
        SetLastErrorText("数据为空");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    BinWorkRequest req;
    ZeroMemory(&req, sizeof(req));
    req.op = 2;
    req.inPtr = (UINT_PTR)data;
    req.inSize = size;
    RunWork(pRet, &req, TRUE);
}

extern "C" void __cdecl Cmd_RegexReplace(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* text = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : NULL;
    const char* pattern = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : NULL;
    const char* replacement = (n > 3 && a[3].m_pText != NULL) ? a[3].m_pText : "";

    if (text == NULL || pattern == NULL || pattern[0] == 0)
    {
        SetLastErrorText("文本或模式为空");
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

// 诊断：返回字节集前 N 字节的十六进制 + 总长度，用来判断资源真实格式。
extern "C" void __cdecl Cmd_DataHead(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    INT size = 0;
    const BYTE* data = BinData(a, n, 1, &size);
    INT want = (n > 2 && a[2].m_int > 0) ? a[2].m_int : 16;
    if (want > 64)
        want = 64;

    char hex[256] = { 0 };
    int pos = 0;
    int total = (data != NULL && size > 0) ? (size < want ? size : want) : 0;
    for (int i = 0; i < total && pos < 200; i++)
        pos += wsprintfA(hex + pos, "%02X ", data[i]);

    char out[320];
    wsprintfA(out, "%s(len=%d)", hex, size);
    SetTextResult(pRet, out, (INT)strlen(out));
}
// ---------------------------------------------------------------------------
// WPF_网页访问：模拟浏览器抓取（托管侧 HttpWebRequest，带浏览器头、自动解 gzip/deflate）
static INT  g_lastHttpStatus = 0;
static char g_lastHttpError[1024] = { 0 };

static void SetHttpError(const char* utf8)
{
    if (g_utf8Mode)
    {
        strncpy_s(g_lastHttpError, sizeof(g_lastHttpError), utf8 ? utf8 : "", _TRUNCATE);
        return;
    }
    g_lastHttpError[0] = 0;
    if (utf8 == NULL || utf8[0] == 0)
        return;
    WCHAR w[512] = { 0 };
    if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 512) <= 0)
        return;
    WideCharToMultiByte(936, 0, w, -1, g_lastHttpError, sizeof(g_lastHttpError), NULL, NULL);
}

extern "C" void __cdecl Cmd_WebFetch(PMDATA_INF pRet, INT n, PMDATA_INF a)
{
    const char* url = (n > 1 && a[1].m_pText != NULL) ? a[1].m_pText : NULL;
    const char* headers = (n > 2 && a[2].m_pText != NULL) ? a[2].m_pText : "";
    INT timeout = (n > 3 && a[3].m_int > 0) ? a[3].m_int : 0;

    g_lastHttpStatus = 0;
    g_lastHttpError[0] = 0;

    if (url == NULL || url[0] == 0)
    {
        SetHttpError("网址为空");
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
    req.timeoutMs = timeout;

    if (!BridgeWork(&req))
    {
        SetHttpError("WPF 桥未就绪（设计期或初始化失败）");
        SetBinResult(pRet, NULL, 0);
        return;
    }

    g_lastHttpStatus = req.count;
    if (req.result != 0)
    {
        SetHttpError(req.error[0] ? req.error : "访问失败");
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